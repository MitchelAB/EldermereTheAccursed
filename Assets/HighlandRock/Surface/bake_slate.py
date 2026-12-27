"""Original weathered slate for the 2.4 m UV0 of SM_SlateCrag and SM_SlateOutcrop.

Run with Blender's bundled python.exe -B bake_slate.py. Only NumPy and stdlib
are needed. V is positive up until PNG serialization, matching the stone studies.
"""
from pathlib import Path
import struct
import zlib

import numpy as np


OUT = Path(__file__).resolve().parent
N = 1024
TILE = 2.4


def smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def fields(u, v):
    rng = np.random.default_rng(937082)

    def cell(x, y, nx, ny, shift=0):
        # Periodic lattice. Sheared cells still repeat at the tile boundaries.
        table = rng.uniform(-1., 1., (ny, nx))
        i, j = np.floor(x).astype(int), np.floor(y).astype(int)
        fx, fy = smooth(0., 1., x-i), smooth(0., 1., y-j)
        def lookup(col, k):
            return table[(k+shift*(col//nx)) % ny, col % nx]
        def row(k):
            return (1.-fx)*lookup(i,k)+fx*lookup(i+1,k)
        return row(j)*(1.-fy)+row(j+1)*fy

    def stone(n):
        return cell(u*n, v*n, n, n)

    bedding = stone(3)
    stain = stone(6)
    coarse = stone(17)
    grit = stone(59)
    dust = stone(173)
    crystals = stone(521)
    fleck = stone(927)
    fracture = .31*grit + .18*dust + .12*crystals + .06*fleck
    # Shale cleavage follows a 1:4 dip and bends around the mineral inclusions.
    x = u + .014*stain + .005*coarse + .005*fracture
    y = v - .25*u + .044*bedding + .019*stain + .004*coarse + .004*fracture
    def layer(n, m):
        return cell(n*x, m*y, n, m, m//4)
    face = layer(4, 16)
    slip = layer(12, 64)
    lamina = layer(32, 216)
    grain = layer(117, 492)
    rough = .38*lamina + .23*grain + .26*crystals + .13*fleck

    # Elongated facets with separate, partially healed fracture networks.
    def facets(px, py, nx, ny):
        jitter = rng.uniform(.11, .89, (ny, nx, 2))
        pigment = rng.uniform(-1., 1., (ny, nx))
        ix, iy = np.floor(px).astype(int), np.floor(py).astype(int)
        a, b, dye = 99., 99., 0.
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                j, i = (iy+dy+(ny//4)*((ix+dx)//nx)) % ny, (ix+dx) % nx
                seed = jitter[j, i]
                d = (px-ix-dx-seed[..., 0])**2 + (py-iy-dy-seed[..., 1])**2
                dye = np.where(d < a, pigment[j, i], dye)
                b = np.minimum(b, np.maximum(a, d))
                a = np.minimum(a, d)
        gap = np.sqrt(b)-np.sqrt(a)
        return gap, dye*smooth(.0, .084, gap)

    gap, slab = facets(4*x, 12*y, 4, 12)
    chips, chip = facets(13*x, 32*y, 13, 32)
    erosion = smooth(-.39, .45, .52*coarse+.49*face+.59*stain+fracture)
    joint = np.exp(-gap*34.)*(.21+.79*erosion)
    bevel = np.exp(-gap*7.2)*(.39+.61*erosion)
    spall = np.exp(-chips*12.)*smooth(-.27, .54, slip+fracture+.34*stain)
    fissure = np.exp(-19.*np.abs(2.7*stain+coarse+.36*grit+.19*dust))
    fault = fissure*smooth(-.1, .5, face+bedding*.65)
    seam = np.exp(-18.*np.abs(face+.22*slip+.053*lamina))*smooth(-.31, .63, stain+.54*grit)
    iron = smooth(.1, .74, .54*stain+.43*coarse+.33*slip+fracture)
    mineral = smooth(.33, .88, .51*dust+.58*crystals+.5*fleck)
    pores = smooth(.48, .88, -crystals*.62-fleck*.59+.23*grain)
    wet = smooth(-.08, .98, -.47*bedding+.48*stain+.32*face+.23*slip+bevel*.31)

    # Dimensions in mm. A broad shallow fracture bevel leads into a tighter cleft.
    relief = (9.*bedding + 4.6*stain + 2.1*coarse + 2.6*face + 1.13*slip
              + 2.15*slab + .83*chip + .76*grit + .39*dust + .89*rough
              - 7.3*joint - 5.7*bevel - 2.65*spall - 3.4*fault - .72*pores + .47*seam)
    # Pigment in sRGB byte values. No directional illumination baked into colour.
    tone = (94. + 8.*bedding + 6.*coarse + 10.*slab + 5.*chip + 7.*slip
            + 9.*grit + 8.*dust + 21.*rough + 7.*fleck + 15.*mineral
            - 18.*pores - 25.*joint - 13.*bevel - 19.*spall - 26.*fault
            - 11.*wet + 30.*seam + 8.*face)
    rgb = np.stack((tone-5.+23.*iron, tone+4.*iron, tone+4.-14.*iron), -1)/255.
    roughness = (.709+.062*face+.08*rough+.058*dust+.042*grain+.081*bevel
                 +.073*spall+.062*pores-.165*wet-.12*mineral-.1*seam)
    return rgb, np.clip(roughness, .37, .96), relief*.001


def chunk(tag, data):
    return struct.pack('>I', len(data))+tag+data+struct.pack('>I', zlib.crc32(tag+data))


def save(name, pixels):
    assert pixels.shape[:2] == (N, N) and np.isfinite(pixels).all()
    data = np.rint(np.clip(pixels[::-1], 0., 1.)*255.).astype(np.uint8)
    header = struct.pack('>IIBBBBB', N, N, 8, 2 if data.ndim == 3 else 0, 0, 0, 0)
    png = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', header)
    if name == 'BaseColor':
        png += chunk(b'sRGB', b'\0')
    raw = b''.join(b'\0'+row.tobytes() for row in data)
    path = OUT / f'Slate_{name}.png'
    path.write_bytes(png+chunk(b'IDAT', zlib.compress(raw, 8))+chunk(b'IEND', b''))
    print(path.name, 'mean byte', data.mean(axis=(0,1)))


def main():
    s = (np.arange(N)+.5)/N
    zeros = np.zeros_like(s)
    for a, b in ((fields(zeros, s), fields(zeros+1, s)), (fields(s, zeros), fields(s, zeros+1))):
        for before, after in zip(a, b):
            assert np.max(np.abs(before-after)) < 1e-9
    rgb, roughness, height = fields(*np.meshgrid(s, s))
    du = (np.roll(height, -1, 1)-np.roll(height, 1, 1))*N/(2*TILE)
    dv = (np.roll(height, -1, 0)-np.roll(height, 1, 0))*N/(2*TILE)
    normal = np.stack((-du, dv, np.ones_like(height)), -1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    assert np.allclose(np.linalg.norm(normal, axis=-1), 1.)
    save('BaseColor', rgb)
    save('Roughness', roughness)
    save('NormalDX', normal*.5+.5)


if __name__ == '__main__':
    main()
