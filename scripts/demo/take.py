"""Records the screen while playing a scripted take. usage: take.py NAME
Writes NAME.mp4, NAME.mp4.ts (first frame clock) and NAME.json (input state at 120 Hz) to build/demo."""
import json,math,os,signal,subprocess,sys,time,pad
from pad import OUT,MONITOR
now=lambda:time.clock_gettime(time.CLOCK_MONOTONIC)
def ease(u): u=min(1,max(0,u)); return u*u*u*(10-15*u+6*u*u)      # minimum-jerk
def bump(t,a,b,r=.18): return ease((t-a)/r)*ease((b-t)/r)
DUR=12.6
# Gyro waypoints: (start, end, yaw counts, pitch counts), relative; 8.73 counts = 1 degree, down is +
GYRO=[(3.2,3.9,91,-12),(4.7,5.7,-300,12),(6.5,7.4,151,-104),(9.0,10.0,60,40),(10.3,10.9,-30,10)]
FIRE=[(4.15,4.5),(5.95,6.3),(7.6,8.0),(11.1,11.6)]
AIM=[(2.8,8.3),(10.1,12.0)]
def state(t):
    s=dict(lx=0,ly=0,rx=0,ry=0,lt=0,rt=0)
    s["ly"]=-bump(t,.3,2.7,.25); s["lx"]=.18*bump(t,1.2,2.2,.3)
    s["rx"]=.42*bump(t,.7,1.4)-.42*bump(t,1.6,2.3)+.75*bump(t,8.5,9.7,.25)
    s["lt"]=max(bump(t,a,b,.12) for a,b in AIM); s["rt"]=max(bump(t,a,b,.07) for a,b in FIRE)
    yaw=sum(d*ease((t-a)/(b-a)) for a,b,d,_ in GYRO); pit=sum(d*ease((t-a)/(b-a)) for a,b,_,d in GYRO)
    if 3.2<t<8.3 or t>9.0:                                         # small hand tremor
        yaw+=1.6*math.sin(5.1*t)+.9*math.sin(11.3*t); pit+=1.2*math.sin(6.3*t+1)
    return s,yaw,pit
def main(name):
    f=os.path.join(OUT,name+".mp4"); p=pad.Pad(); rec=None; log=[]
    try:
        p.activate()
        rec=subprocess.Popen(["gpu-screen-recorder","-w",MONITOR,"-f","60","-fm","cfr","-cursor","no","-q","ultra","-k","h264","-write-first-frame-ts","yes","-o",f],stdout=subprocess.DEVNULL,stderr=open(f+".log","w"))
        time.sleep(1.5); t0=now(); last={}; mx=my=0; i=0
        while (t:=now()-t0)<DUR:
            s,yaw,pit=state(t)
            ch={k:round(v,3) for k,v in s.items() if last.get(k)!=round(v,3)}
            if ch: p.ax(**ch); last.update(ch)
            dx,dy=round(yaw)-mx,round(pit)-my; p.move(dx,dy); mx+=dx; my+=dy
            log.append([now(),last["lx"],last["ly"],last["rx"],last["ry"],last["lt"],last["rt"],mx,my])
            i+=1; time.sleep(max(0,t0+i/120-now()))
        print("take ok,",len(log),"ticks")
    except pad.LostFocus as x: print("LOST FOCUS",x)
    finally:
        p.close()
        if rec: time.sleep(.4); rec.send_signal(signal.SIGINT); rec.wait(20)
    json.dump(dict(cols="t lx ly rx ry lt rt mx my".split(),rows=log),open(f[:-4]+".json","w"))
if __name__=="__main__": main(sys.argv[1])
