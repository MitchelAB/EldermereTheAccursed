"""Original loop and atmospheric sprite sheets. Run with Blender's bundled NumPy."""
from pathlib import Path
import struct, wave, zlib
import numpy as np

ROOT=Path(__file__).resolve().parent
rng=np.random.default_rng(1549)


def png(name, rgba):
    image=np.uint8(np.clip(rgba*255,0,255))
    height,width=image.shape[:2]
    def chunk(tag,data):
        return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data))
    scan=b"".join(bytes([0])+line.tobytes() for line in image)
    (ROOT/(name+".png")).write_bytes(bytes.fromhex("89504e470d0a1a0a")+
        chunk(b"IHDR",struct.pack(">2I5B",width,height,8,6,0,0,0))+
        chunk(b"IDAT",zlib.compress(scan,7))+chunk(b"IEND",b""))


def grain(h,w):
    noise=np.zeros((h,w))
    for n in range(7):
        grid=rng.normal(size=(3*2**n,5*2**n))
        x=np.linspace(0,grid.shape[1],w,endpoint=False)
        y=np.linspace(0,grid.shape[0],h,endpoint=False)
        rows=np.stack([np.interp(x,np.arange(len(row)),row,period=len(row)) for row in grid])
        yi=y.astype(int)
        frac=(y-yi)[:,None]
        noise+=(rows[yi]*(1-frac)+rows[(yi+1)%len(rows)]*frac)*.63**n
    return noise


def textures():
    y,x=np.mgrid[-1:1:384j,-1:1:1024j]
    fog=np.clip(.47+grain(*x.shape)*.23,0,1)*(1-x*x)**2*(1-y*y)**3
    png("T_DawnVeil",np.stack([np.ones_like(x)]*3+[fog],-1))
    y,x=np.mgrid[-1:1:64j,-1:1:64j]
    png("T_DawnCinder",np.stack([np.ones_like(x)]*3+[np.exp(-5*(x*x+y*y)**.51)],-1))
    # Loop a rising turbulence field through a tapered bed of coals.
    h,w=192,128
    field=grain(h*2,w)
    sheet=np.zeros((h*8,w*8,4))
    y,x=np.mgrid[1:0:h*1j,-1:1:w*1j]
    for i in range(64):
        t=i*np.pi/32
        drift=.18*np.sin(t*2+y*10)+.09*np.sin(t*4-y*21)
        noise=np.roll(field,-i*6,axis=0)[:h]
        mass=1.12-y*1.55-abs(x+y*drift)*1.55+noise*(.13+.18*y)+.11*np.sin(x*24+t*3+y*9)
        alpha=np.clip(mass*6,0,1)*np.clip(y*18,0,1)*np.clip((1-y)*10,0,1)*np.clip((1-abs(x))*9,0,1)
        pix=np.stack([np.ones_like(y),.19+mass*.84,.045+mass**2*.51,alpha],-1)
        sheet[i//8*h:(i//8+1)*h,i%8*w:(i%8+1)*w]=pix
    png("T_DawnFire",sheet)


def sound():
    rate=32000
    seconds=40
    count=rate*seconds
    t=np.arange(count)/rate
    phase=2*np.pi*t/seconds
    channels=[]
    for ch in (-1,1):
        def tone(f):
            return np.sin(round(f*seconds)*phase+ch*.21)
        def wind(freq):
            knots=rng.standard_normal(int(seconds*freq))
            return np.interp(t*freq,np.arange(len(knots)),knots,period=len(knots))
        bed=.041*wind(125)+.011*wind(850)+.003*wind(4500)
        bed*=.75+.26*np.cos(phase*3+ch)+.21*np.sin(phase*5)
        for i,f in enumerate((55,82.4,110,164.81,220,246.94,261.63,329.63)):
            breath=.5+.5*np.sin(phase*(i%3+1)+i*1.41)
            bed+=.057/(1+.31*i)*breath*(tone(f)+.37*tone(f+ch*.14))
        for j,f in enumerate((146.83,220,196,164.81,110)):
            age=(t-1.9-j*8)%seconds
            for ratio,amp in ((1,.08),(2.008,.034),(2.71,.021),(4.12,.01),(5.44,.008)):
                bed+=amp*np.sin(age*2*np.pi*f*ratio+ch*.1)*np.exp(-age*ratio*.49)*(1-np.exp(-age*32))
        for at in rng.integers(0,count-1600,135):
            k=np.arange(1600)
            bed[at:at+1600]+=rng.random()*.023*rng.normal(size=1600)*np.exp(-k/160)
        channels.append(bed)
    mix=np.stack(channels,axis=-1)
    mix*=.69/np.max(abs(mix))
    with wave.open(str(ROOT/"A_EverlightVigil.wav"),"wb") as wav:
        wav.setparams((2,2,rate,count,"NONE","NONE"))
        wav.writeframes(np.int16(mix*32767).tobytes())
    print("Stereo loop, 40 seconds. RMS",np.sqrt(np.mean(mix**2)))


if __name__=="__main__":
    textures()
    sound()
