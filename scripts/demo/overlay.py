"""Draws the controller overlay on a take. usage: overlay.py NAME [--still SEC...]
Reads NAME.{mp4,json,mp4.ts} from build/demo and writes NAME-overlay.mp4 there, or NAME-SEC.jpg stills."""
import bisect,json,math,os,subprocess,sys
from concurrent.futures import ProcessPoolExecutor
import cairo
from PIL import Image
T=os.path.dirname(os.path.abspath(__file__)); D=os.environ.get("DEMO_DIR",T+"/../../build/demo")+"/"
W,H=640,480; S=2; POS=(28,24); FPS=60
# cuts off the FPS counter and the strip of desktop below the 2560x1440 window
CROP="crop=2496:1404:32:16,scale=1920:1080:flags=lanczos"
ACC=(1.0,.78,.25); LAG=8/60                                # game and capture latency, measured with sync.py
DEG=360/3142          # dots per 360 from the plugin settings
def load(n):
    r=json.load(open(D+n+".json"))["rows"]; ts=int(open(D+n+".mp4.ts").read().split("\n")[1].split()[0])/1e6
    t=[x[0]-ts+LAG for x in r]; yaw=pit=0; out=[]; pm=(0,0); pt=t[0]
    for ti,x in zip(t,r):                # tilt follows the mouse and eases back to centre
        k=math.exp(-(ti-pt)/1.6); pt=ti
        yaw=yaw*k+(x[7]-pm[0])*DEG; pit=pit*k+(x[8]-pm[1])*DEG; pm=(x[7],x[8]); out.append((yaw,pit))
    return t,r,out
def rr(c,x,y,w,h,r):
    c.new_sub_path()
    for cx,cy,a in((x+w-r,y+r,-90),(x+w-r,y+h-r,0),(x+r,y+h-r,90),(x+r,y+r,180)): c.arc(cx,cy,r,math.radians(a),math.radians(a+90))
    c.close_path()
def text(c,s,x,y,sz,col):
    c.select_font_face("Noto Sans",cairo.FONT_SLANT_NORMAL,cairo.FONT_WEIGHT_BOLD); c.set_font_size(sz)
    e=c.text_extents(s); c.move_to(x-e.width/2-e.x_bearing,y-e.height/2-e.y_bearing); c.set_source_rgba(*col); c.show_text(s)
def mix(v,a=(.20,.22,.24)): return tuple(p+(q-p)*v for p,q in zip(a,ACC))
def pad_img(s):
    im=cairo.ImageSurface(cairo.FORMAT_ARGB32,600*S,390*S); c=cairo.Context(im); c.scale(S,S)
    line=(.92,.94,.95,1)
    for x,v,n in((112,s["lt"],"LT"),(408,s["rt"],"RT")):       # triggers
        rr(c,x,8,80,46,14); c.set_source_rgba(.13,.14,.16,1); c.fill_preserve(); c.save(); c.clip()
        c.rectangle(x,8+46*(1-v),80,46*v); c.set_source_rgb(*ACC); c.fill(); c.restore()
        rr(c,x,8,80,46,14); c.set_line_width(3); c.set_source_rgba(*line); c.stroke()
        text(c,n,x+40,30,20,(.05,.05,.05,1) if v>.6 else line)
    for x in(100,396): rr(c,x,50,104,20,9); c.set_source_rgba(.24,.26,.28,1); c.fill_preserve(); c.set_source_rgba(*line); c.set_line_width(2.5); c.stroke()
    c.move_to(150,64); c.curve_to(220,54,380,54,450,64); c.curve_to(530,72,556,150,574,262)
    c.curve_to(590,360,528,392,478,338); c.curve_to(440,292,420,284,380,284); c.line_to(220,284)
    c.curve_to(180,284,160,292,122,338); c.curve_to(72,392,10,360,26,262); c.curve_to(44,150,70,72,150,64); c.close_path()
    c.set_source_rgba(.11,.12,.14,1); c.fill_preserve(); c.set_line_width(4); c.set_source_rgba(*line); c.stroke()
    for dx,dy in((0,-22),(0,22),(-22,0),(22,0)): rr(c,215+dx-11,222+dy-11,22,22,4); c.set_source_rgba(.3,.32,.34,1); c.fill()
    for n,dx,dy in(("Y",0,-34),("A",0,34),("X",-34,0),("B",34,0)):
        c.new_sub_path(); c.arc(462+dx,142+dy,17,0,7); c.set_source_rgba(.24,.26,.28,1); c.fill(); text(c,n,462+dx,142+dy,17,line)
    for x in(264,336): rr(c,x-14,132,28,14,7); c.set_source_rgba(.3,.32,.34,1); c.fill()
    for x,y,a,b in((138,142,"lx","ly"),(385,222,"rx","ry")):     # sticks
        m=min(1,math.hypot(s[a],s[b])*1.6)
        c.new_sub_path(); c.arc(x,y,45,0,7); c.set_source_rgba(.05,.05,.06,1); c.fill_preserve(); c.set_line_width(3); c.set_source_rgba(*mix(m,(.6,.62,.64))); c.stroke()
        c.new_sub_path(); c.arc(x+s[a]*24,y+s[b]*24,28,0,7); c.set_source_rgb(*mix(m,(.42,.44,.47))); c.fill_preserve(); c.set_line_width(3); c.set_source_rgba(*line); c.stroke()
    return Image.frombuffer("RGBA",(im.get_width(),im.get_height()),bytes(im.get_data()),"raw","BGRA",0,1)
def solve(A,b):
    n=len(b); M=[r[:]+[v] for r,v in zip(A,b)]
    for i in range(n):
        p=max(range(i,n),key=lambda k:abs(M[k][i])); M[i],M[p]=M[p],M[i]
        for k in range(n):
            if k!=i:
                f=M[k][i]/M[i][i]; M[k]=[u-f*v for u,v in zip(M[k],M[i])]
    return [M[i][n]/M[i][i] for i in range(n)]
def tilt(im,yaw,pit):
    y,p=math.radians(yaw),math.radians(pit); w,h=im.size; F=1500*S/2; pts=[]
    for u,v in((0,0),(w,0),(w,h),(0,h)):  # turning right brings the right side closer, up brings the top closer
        X,Y=u-w/2,v-h/2; z=X*math.sin(y)+Y*math.sin(p)*math.cos(y); X2=X*math.cos(y); Y2=Y*math.cos(p)
        k=F/(F-z); pts.append((W*S/2+X2*k*.92,205*S+Y2*k*.92))
    A=[];b=[]
    for (x,yy),(u,v) in zip(pts,((0,0),(w,0),(w,h),(0,h))):
        A+= [[x,yy,1,0,0,0,-u*x,-u*yy],[0,0,0,x,yy,1,-v*x,-v*yy]]; b+=[u,v]
    return im.transform((W*S,H*S),Image.PERSPECTIVE,solve(A,b),Image.BICUBIC)
def frame(a):
    s,yaw,pit,trail,g=a
    bg=cairo.ImageSurface(cairo.FORMAT_ARGB32,W*S,H*S); c=cairo.Context(bg); c.scale(S,S)
    rr(c,0,0,W,H,26); c.set_source_rgba(.03,.04,.05,.62); c.fill()
    look=min(1,math.hypot(s["rx"],s["ry"])*2.5); move=min(1,math.hypot(s["lx"],s["ly"])*2)
    for x,w,n,v in((16,170,"MOVE",move),(196,248,"RIGHT STICK",look),(454,170,"GYRO",g)):
        rr(c,x,414,w,52,26); c.set_source_rgba(*mix(v,(.15,.16,.18)),1); c.fill()
        text(c,n,x+w/2,440,27,(.05,.05,.05,1) if v>.5 else (.62,.65,.68,1))
    im=Image.frombuffer("RGBA",(W*S,H*S),bytes(bg.get_data()),"raw","BGRa",0,1)
    im.alpha_composite(tilt(pad_img(s),yaw*1.35,pit*1.35))
    if g>.02:                             # trail of the gyro movement
        fg=cairo.ImageSurface(cairo.FORMAT_ARGB32,W*S,H*S); c=cairo.Context(fg); c.scale(S,S); c.set_line_cap(cairo.LINE_CAP_ROUND)
        cx,cy=W/2,205
        for i in range(1,len(trail)):
            q=i/len(trail); (x0,y0),(x1,y1)=trail[i-1],trail[i]
            c.set_line_width(3+9*q); c.set_source_rgba(*ACC,q*g); c.move_to(cx+x0*7,cy+y0*7); c.line_to(cx+x1*7,cy+y1*7); c.stroke()
        x,y=trail[-1]; c.arc(cx+x*7,cy+y*7,11,0,7); c.set_source_rgba(1,1,1,g); c.fill()
        im.alpha_composite(Image.frombuffer("RGBA",(W*S,H*S),bytes(fg.get_data()),"raw","BGRa",0,1))
    return im.resize((W,H),Image.LANCZOS).tobytes()
def args(L,tv):
    t,r,tl=L; at=lambda q:min(max(bisect.bisect_right(t,q)-1,0),len(t)-1); i=at(tv); x=r[i]
    s=dict(zip("lx ly rx ry lt rt".split(),x[1:7])); y,p=tl[i]
    j=at(tv-.15); sp=math.hypot(r[i][7]-r[j][7],r[i][8]-r[j][8])*DEG/.15      # deg/s
    g=max(0,min(1,(sp-2.5)/8)); return s,y,p,[tl[at(tv-.35+.35*k/20)] for k in range(21)],g
def main():
    n=sys.argv[1]; L=load(n); v=D+n+".mp4"
    if "--still" in sys.argv:
        for q in sys.argv[3:]:
            o=Image.frombytes("RGBA",(W,H),frame(args(L,float(q))))
            raw=subprocess.run(["ffmpeg","-v","error","-ss",q,"-i",v,"-frames:v","1","-vf",CROP,"-f","rawvideo","-pix_fmt","rgba","-"],capture_output=True).stdout
            b=Image.frombytes("RGBA",(1920,1080),raw); b.alpha_composite(o,POS); b.convert("RGB").save(D+f"{n}-{q}.jpg")
        return
    a,b=L[0][0],L[0][-1]; N=int((b-a)*FPS)
    ff=subprocess.Popen(["ffmpeg","-v","error","-y","-ss",f"{a:.4f}","-i",v,"-f","rawvideo","-pix_fmt","rgba","-s",f"{W}x{H}","-r",str(FPS),"-i","-",
      "-filter_complex",f"[0:v]{CROP}[g];[g][1:v]overlay={POS[0]}:{POS[1]}:shortest=1,format=yuv420p","-an","-c:v","libx264","-crf","18","-preset","fast","-movflags","+faststart",D+n+"-overlay.mp4"],stdin=subprocess.PIPE)
    with ProcessPoolExecutor(max(2,os.cpu_count()//2)) as ex:
        for f in ex.map(frame,(args(L,a+k/FPS) for k in range(N)),chunksize=8): ff.stdin.write(f)
    ff.stdin.close(); sys.exit(ff.wait())
if __name__=="__main__": main()
