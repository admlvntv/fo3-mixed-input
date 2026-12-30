"""Drives Steam's virtual pad and mouse, only while Fallout 3 has focus."""
import subprocess, threading, time, os, sys, evdev
from evdev import ecodes as e
T=os.path.dirname(os.path.abspath(__file__)); GAME="steam_app_22370"
OUT=os.environ.get("DEMO_DIR",os.path.join(T,"../../build/demo"))      # recordings, never committed
MONITOR=os.environ.get("DEMO_MONITOR","DP-1")
os.makedirs(OUT,exist_ok=True)
def kwin(js,keep=False):
    name="fo3demo_"+js.split('.')[0]; b=["qdbus6","org.kde.KWin"]
    subprocess.run(b+["/Scripting","org.kde.kwin.Scripting.unloadScript",name],capture_output=True)
    n=subprocess.run(b+["/Scripting","org.kde.kwin.Scripting.loadScript",f"{T}/{js}",name],capture_output=True,text=True).stdout.strip()
    subprocess.run(b+[f"/Scripting/Script{n}","org.kde.kwin.Script.run"],capture_output=True)
    if not keep: time.sleep(.3); subprocess.run(b+["/Scripting","org.kde.kwin.Scripting.unloadScript",name],capture_output=True)
class LostFocus(Exception): pass
class Pad:
    B=dict(a=e.BTN_SOUTH,b=e.BTN_EAST,x=e.BTN_NORTH,y=e.BTN_WEST,lb=e.BTN_TL,rb=e.BTN_TR,back=e.BTN_SELECT,start=e.BTN_START,l3=e.BTN_THUMBL,r3=e.BTN_THUMBR)
    A=dict(lx=e.ABS_X,ly=e.ABS_Y,rx=e.ABS_RX,ry=e.ABS_RY,lt=e.ABS_Z,rt=e.ABS_RZ,hx=e.ABS_HAT0X,hy=e.ABS_HAT0Y)
    def __init__(s):
        s.focus=None; s.log=[]; s.held=set()
        devs=[evdev.InputDevice(p) for p in evdev.list_devices()]
        s.pad=next(d for d in devs if d.name.startswith("Microsoft X-Box 360 pad"))
        s.mouse=next(d for d in devs if "Steam Controller Puck" in d.name and e.EV_REL in d.capabilities())
        s.j=subprocess.Popen(["journalctl","--user","-f","-n0","-o","cat"],stdout=subprocess.PIPE,text=True)
        threading.Thread(target=s._watch,daemon=True).start(); time.sleep(.4)
        kwin("watch.js",keep=True); time.sleep(.4)
    def _watch(s):
        for l in s.j.stdout:
            if "FO3FOCUS|" in l: s.focus=l.strip().split("|")[-1]
    def activate(s):
        kwin("activate.js"); t=time.time()
        while s.focus!=GAME:
            if time.time()-t>5: raise LostFocus(s.focus)
            time.sleep(.05)
        time.sleep(2)
    def _w(s,d,evs,rec):
        if s.focus!=GAME: s.release(); raise LostFocus(s.focus)
        for x in evs: d.write(*x)
        d.syn(); s.log.append((time.clock_gettime(time.CLOCK_MONOTONIC),)+rec)
    def btn(s,n,v): s._w(s.pad,[(e.EV_KEY,s.B[n],v)],(n,v))
    def ax(s,**k):
        for n,v in k.items():
            m=255 if n in("lt","rt") else 1 if n[0]=="h" else 32767
            s._w(s.pad,[(e.EV_ABS,s.A[n],int(round(v*m)))],(n,v))
    def move(s,dx,dy):
        if dx or dy: s._w(s.mouse,[(e.EV_REL,e.REL_X,dx),(e.EV_REL,e.REL_Y,dy)],("mouse",dx,dy))
    def tap(s,n,t=.12,after=.4):
        if n in("up","down","left","right"):
            k,v={"up":("hy",-1),"down":("hy",1),"left":("hx",-1),"right":("hx",1)}[n]; s.ax(**{k:v}); time.sleep(t); s.ax(**{k:0})
        else: s.btn(n,1); time.sleep(t); s.btn(n,0)
        time.sleep(after)
    def release(s):
        for b in s.B.values(): s.pad.write(e.EV_KEY,b,0)
        for a in s.A.values(): s.pad.write(e.EV_ABS,a,0)
        s.pad.syn()
    def close(s):
        s.release(); s.j.terminate()
        subprocess.run(["qdbus6","org.kde.KWin","/Scripting","org.kde.kwin.Scripting.unloadScript","fo3demo_watch"],capture_output=True)
def shot(name):
    p=os.path.join(OUT,name+".png")
    r=subprocess.run(["gpu-screen-recorder","-w",MONITOR,"-cursor","no","-o",p],capture_output=True,text=True)
    if r.returncode: print("shot failed",r.stderr[-600:]); return
    subprocess.run(["magick",p,"-resize","1280x",p[:-4]+".jpg"]); os.remove(p)
if __name__=="__main__":
    # usage: pad.py cmd...   e.g. tap:a wait:2 shot:menu
    p=Pad()
    try:
        p.activate()
        for c in sys.argv[1:]:
            k,_,v=c.partition(":")
            if k=="tap": p.tap(v)
            elif k=="wait": time.sleep(float(v))
            elif k=="shot": shot(v)
            elif k=="mouse": x,y=map(int,v.split(",")); p.move(x,y)
            elif k=="ax": n,x=v.split("="); p.ax(**{n:float(x)})
        print("ok, focus",p.focus)
    except LostFocus as x: print("LOST FOCUS ->",x)
    finally: p.close()
