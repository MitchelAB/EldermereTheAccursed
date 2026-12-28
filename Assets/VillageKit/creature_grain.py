"""Tileable packed pigment / roughness and DirectX tangent normals for the chapter rigs."""
from pathlib import Path
import bpy
import numpy as np

root=Path(__file__).resolve().parent
n=512
y,x=np.mgrid[:n,:n]*2*np.pi/n
rng=np.random.default_rng(3827)
def field(width,height):
    # Spectral synthesis keeps both the values and derivatives periodic.
    u=np.fft.fftfreq(n)*n
    power=(u[:,None]/height)**2+(u[None,:]/width)**2
    z=np.fft.ifft2(np.fft.fft2(rng.normal(size=(n,n)))*np.exp(-power)).real
    return z/z.std()

def save(name,channels):
    image=bpy.data.images.new('T_'+name,width=n,height=n,alpha=False)
    image.colorspace_settings.name='Non-Color'
    data=np.stack([*channels,np.ones_like(x)],axis=-1)
    image.pixels.foreach_set(np.clip(data,0,1).astype('f').ravel())
    image.filepath_raw=str(root/('T_'+name+'.png'))
    image.file_format='PNG'
    image.save()

for name in ('Horn','Pelt','Chitin'):
    broad=field(8,8)
    flecks=field(110,110)
    if name=='Horn':
        grain=np.sin(95*y+1.8*field(5,12))+.45*field(120,10)
    elif name=='Pelt':
        grain=field(155,23)+.5*field(48,9)
    else:
        grain=field(49,49)+np.minimum(flecks+1,0)*1.7
    height=.36*grain+.11*flecks+.17*broad
    save(name+'Mask',(.52+.11*broad+.092*grain+.046*flecks,.51-.14*height,.5+.08*flecks))
    dx=np.roll(height,1,1)-np.roll(height,-1,1)
    dy=np.roll(height,-1,0)-np.roll(height,1,0)
    normal=np.stack([dx,dy,np.full_like(x,3.5)])
    save(name+'Normal',normal/np.linalg.norm(normal,axis=0)*.5+.5)
    print('Generated',name,flush=True)
