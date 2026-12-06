"""Bake periodic harbor slope maps and four small reflection profiles of the actual ferry."""
import json
from pathlib import Path
import struct

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent


def bake_waves():
    # A directional, band-limited spectrum supplies slopes with continuous boundaries
    # and breaking wavelets of many lengths. Independent wave phases repeat only at the tile.
    size = 512
    rng = np.random.default_rng(215)
    kx, ky = np.meshgrid(np.fft.fftfreq(size) * size, np.fft.fftfreq(size) * size)
    length = np.hypot(kx, ky)
    safe = np.maximum(length, .01)
    wind = (.90 * kx + .43 * ky) / safe
    crossing = (.21 * kx - .98 * ky) / safe
    energy = (np.exp(-(2.5 / safe)**2) / safe**3.8 *
              np.exp(-(safe / 82)**2) * (.06 + .77 * wind**6 + .17 * crossing**4))
    wave = np.fft.fft2(rng.normal(size=(size, size))) * np.sqrt(energy)
    dx = np.fft.ifft2(wave * 1j * kx).real
    dy = np.fft.ifft2(wave * 1j * ky).real
    scale = max(dx.std(), dy.std()) * 3.3
    height = np.fft.ifft2(wave).real
    ridge = np.fft.ifft2(wave * length**1.35).real
    channels = [dx/scale, dy/scale, height/(3*height.std()), ridge/(3*ridge.std())]
    rgba = np.clip((np.stack(channels, axis=2) * .5 + .5)*255 + .5, 0, 255).astype('uint8')
    Image.fromarray(rgba).save(HERE/'HarborWaveField.png')


def bake_ferry():
    # Orthographic profiles carry the real boat's silhouette and material breaks
    # into the reflection even on platforms without screen-space reflections.
    data = (HERE.parent/'Terminal/SM_CoastFerry.glb').read_bytes()
    n = struct.unpack_from('<I', data, 12)[0]
    model = json.loads(data[20:20+n])
    binary = data[28+n:]
    def array(index):
        item = model['accessors'][index]
        view = model['bufferViews'][item['bufferView']]
        width = {'VEC3': 3, 'SCALAR': 1}[item['type']]
        dtype = {5126: '<f4', 5123: '<u2', 5125: '<u4'}[item['componentType']]
        stride = np.dtype(dtype).itemsize
        return np.ndarray((item['count'],width),dtype=dtype,buffer=binary,
                          offset=view.get('byteOffset',0)+item.get('byteOffset',0),
                          strides=(view.get('byteStride',stride*width),stride))
    primitives = []
    for primitive in model['meshes'][0]['primitives']:
        # glTF -> Unreal, then the stage's bow-west rotation.
        pos = array(primitive['attributes']['POSITION'])[:,[0,2,1]] * [-1.,-1.,1.]
        normals = array(primitive['attributes']['NORMAL'])[:,[0,2,1]] * [-1.,-1.,1.]
        triangles = array(primitive['indices']).reshape(-1,3)
        surface = model['materials'][primitive['material']]['pbrMetallicRoughness']
        base = np.array(surface['baseColorFactor'][:3])
        primitives.append((pos,normals,triangles,base))
    w,h = 768,384
    atlas = Image.new('RGBA',(w*2,h*2))
    for panel,(depth,near) in enumerate(((1,-1),(1,1),(0,-1),(0,1))):
        horizontal = 1-depth
        half_width = 8.0 if depth == 1 else 3.0
        color = np.zeros((h,w,4),dtype='uint8')
        zbuffer = np.full((h,w),-np.inf)
        for pos,normals,triangles,base in primitives:
            screen = np.column_stack(((.5 + .5*pos[:,horizontal]/half_width)*w,
                                      (5.30-pos[:,2])/6.2*h))
            light = np.clip(normals @ np.array([-.48,-.53,.70]),0,1)
            illumination = (.40+.60*light[:,None]) * np.array([1.03,.98,.91])
            rgb = np.clip((base*illumination)**(1/2.2)*255,0,255)
            for ids in triangles:
                a,b,c = screen[ids]
                low = np.maximum(0,np.floor(np.minimum(a,np.minimum(b,c))).astype(int))
                high = np.minimum([w-1,h-1],np.ceil(np.maximum(a,np.maximum(b,c))).astype(int))
                if (low>high).any(): continue
                sy,sx = np.mgrid[low[1]:high[1]+1,low[0]:high[0]+1] + .5
                det = (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
                if abs(det)<1e-8: continue
                v = ((sx-a[0])*(c[1]-a[1])-(sy-a[1])*(c[0]-a[0]))/det
                t = ((b[0]-a[0])*(sy-a[1])-(b[1]-a[1])*(sx-a[0]))/det
                u = 1-v-t
                weights = np.stack([u,v,t],axis=2)
                distance = (weights @ pos[ids,depth])*near
                ys,xs = slice(low[1],high[1]+1),slice(low[0],high[0]+1)
                active = (u>=0)&(v>=0)&(t>=0)&(distance>zbuffer[ys,xs])
                if not active.any(): continue
                zbuffer[ys,xs][active] = distance[active]
                color[ys,xs,:3][active] = (weights @ rgb[ids])[active].astype('uint8')
                color[ys,xs,3][active] = 255
        atlas.paste(Image.fromarray(color),((panel%2)*w,(panel//2)*h))
    atlas.resize((1024,512),Image.Resampling.LANCZOS).save(HERE/'FerryReflectionProfiles.png')


if __name__ == '__main__':
    bake_waves()
    bake_ferry()
