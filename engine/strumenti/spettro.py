# Gli spettrogrammi di più registrazioni in un foglio, in scala logaritmica: spettro.py uscita.png "titolo=file.wav"… Serve a controllare i suoni con gli occhi. Vuole numpy, scipy e Pillow
import sys, numpy as np
from scipy.io import wavfile
from scipy import signal
from PIL import Image, ImageDraw, ImageFont
W,H=620,250
FT=ImageFont.truetype('DejaVuSans.ttf',13)
fogli=[]
for voce in sys.argv[2:]:
    titolo,f=voce.split('=',1) if '=' in voce else (voce.split('/')[-1],voce)
    sr,x=wavfile.read(f); x=x.astype(float)/32000; m=x.mean(1)
    n=4096; hop=max(1,len(m)//W)
    fr,t,S=signal.stft(m,sr,nperseg=n,noverlap=n-hop if hop<n else 0,boundary=None)
    S=20*np.log10(np.abs(S)+1e-7)
    ax=np.geomspace(25,18000,H); idx=np.interp(ax,fr,np.arange(len(fr)))
    lo=np.floor(idx).astype(int); hi=np.minimum(lo+1,len(fr)-1); w=(idx-lo)[:,None]
    G=S[lo]*(1-w)+S[hi]*w
    for k in range(H):   # sopra i bin larghi: massimo nella banda
        a,b=int(idx[k]),int(idx[min(H-1,k+1)])+1
        if b-a>1: G[k]=S[a:b].max(0)
    v=np.clip((G+95)/75,0,1); xs=np.linspace(0,G.shape[1]-1,W).astype(int); v=v[::-1][:,xs]
    rgb=np.stack([np.clip(v*2.2-.6,0,1),np.clip(v*2-1,0,1),np.clip(np.sin(v*3.1)*.8+(v>.8)*.3,0,1)],2)
    im=Image.fromarray((rgb*255).astype('uint8')); d=ImageDraw.Draw(im)
    for hz in (50,100,200,500,1000,2000,5000,10000):
        y=H-1-int(np.interp(np.log(hz),np.log(ax),np.arange(H))); d.line([(0,y),(6,y)],fill=(255,255,255)); d.text((8,y-5),str(hz),fill=(200,200,200))
    t=f'{titolo}, {len(m)/sr:.0f} s'; d.text((W-8-d.textlength(t,font=FT),5),t,fill=(255,255,140),font=FT); fogli.append(im)
c=2; r=(len(fogli)+c-1)//c; o=Image.new('RGB',(c*(W+6),r*(H+6)))
for i,im in enumerate(fogli): o.paste(im,((i%c)*(W+6),(i//c)*(H+6)))
o.save(sys.argv[1])
