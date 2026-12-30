"""Measures the lag between logged mouse movement and camera movement on screen."""
import json,os,subprocess,sys,numpy as np
n=sys.argv[1]; D=os.environ.get("DEMO_DIR",os.path.dirname(os.path.abspath(__file__))+"/../../build/demo")+"/"
r=np.array(json.load(open(D+n+".json"))["rows"]); ts=int(open(D+n+".mp4.ts").read().split("\n")[1].split()[0])/1e6
t=r[:,0]-ts; a=t[0]+3.1; w,h=640,150
raw=subprocess.run(["ffmpeg","-v","error","-ss",f"{a:.4f}","-t","5","-i",D+n+".mp4","-vf",f"crop=1500:352:900:500,scale={w}:{h},format=gray","-f","rawvideo","-"],capture_output=True).stdout
f=np.frombuffer(raw,np.uint8).reshape(-1,h,w).astype(float); win=np.hanning(w)*np.hanning(h)[:,None]
dx=[]
for p,q in zip(f,f[1:]):
    P=np.fft.fft2((p-p.mean())*win); Q=np.fft.fft2((q-q.mean())*win); c=P*np.conj(Q); c=np.fft.ifft2(c/(abs(c)+1e-3)).real
    c=np.roll(c,w//2,1); row=c[[0,1,2,3,4,5,-1,-2,-3,-4,-5]].max(0); dx.append(row.argmax()-w//2)
dx=np.array(dx,float); k=np.arange(len(dx))
best=[]
for lag in np.arange(-5,13):
    m=lambda q:np.interp(a+(q-lag)/60,t,r[:,7])
    best.append((round(float(np.corrcoef(m(k+1)-m(k),dx)[0,1]),3),int(lag)))
print("best (correlation, camera lag in frames):",sorted(best,reverse=True)[:4])
