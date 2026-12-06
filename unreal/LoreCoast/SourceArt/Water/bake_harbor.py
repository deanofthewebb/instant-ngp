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
    bake_hull_contact(primitives)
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


def bake_hull_contact(primitives):
    # Slice the authored hull exactly at its waterline. Each texel stores the
    # outward gradient and signed distance to the nearest waterline segment.
    w,h = 256,128
    x,y = np.meshgrid(((np.arange(w)+.5)/w-.5)*21, ((np.arange(h)+.5)/h-.5)*11)
    samples = np.stack([x,y],axis=2)
    best = np.full((h,w),1e9)
    nearest = np.zeros((h,w,2))
    inside = np.zeros((h,w),dtype=bool)
    for points,_,triangles,_ in primitives:
        triangle = points[triangles]
        crosses = triangle[:,:,2].min(1)<0
        crosses &= triangle[:,:,2].max(1)>0
        for face in triangle[crosses]:
            cross = []
            for a,b in zip(face,np.roll(face,-1,axis=0)):
                if (a[2]<0) != (b[2]<0):
                    cross.append(a[:2] + (b[:2]-a[:2]) * (-a[2]/(b[2]-a[2])))
            if len(cross)!=2: continue
            a,b = cross
            ab = b-a
            if ab@ab < 1e-15: continue
            t = np.clip(((samples-a)@ab)/(ab@ab),0.,1.)
            delta = samples-(a+t[:,:,None]*ab)
            squared = np.sum(delta*delta,axis=2)
            update = squared<best
            best[update] = squared[update]
            nearest[update] = delta[update]
            if abs(ab[1])>1e-8:
                inside ^= ((a[1]>y)!=(b[1]>y)) & (x<(a[0]+ab[0]*(y-a[1])/ab[1]))
    dist = np.sqrt(best)
    sign = np.where(inside,-1.,1.)
    grad = nearest * (sign/np.maximum(.000001,dist))[:,:,None]
    encoded = np.dstack((grad*.5+.5, np.clip(.5+sign*dist/4.,0,1)))
    Image.fromarray(np.uint8(np.clip(encoded,0,1)*255+.5)).save(HERE/'FerryHullWaterline.png')


def bake_sheet():
    # Finer near the promenade (including the berth), progressively coarser out
    # to the existing ten-kilometer horizon. No second layer can intersect it.
    positive = np.r_[np.arange(0,22,.60),np.arange(22,41,1.6),np.arange(42,72,3.5),
                     [76.,90.,115.,145.,185.,250.,550.,1700.,10000.]]
    ticks = np.r_[-positive[:0:-1],positive].astype('<f4')
    x,z = np.meshgrid(ticks-4,ticks+7)
    pts = np.stack([x,np.zeros_like(x),z],axis=2).reshape(-1,3).astype('<f4')
    norm = np.tile(np.array([0,1,0],dtype='<f4'),(len(pts),1))
    rows = np.arange(len(pts),dtype='<u2').reshape(x.shape)
    a,b,c,d = rows[:-1,:-1].ravel(),rows[:-1,1:].ravel(),rows[1:,:-1].ravel(),rows[1:,1:].ravel()
    idx = np.stack([a,c,b,b,c,d],axis=1).ravel().astype('<u2')
    uv = pts[:,[0,2]] * .01
    arrays = [pts,norm,idx,uv]
    views = []
    binary = bytearray()
    for data in arrays:
        views.append(dict(buffer=0,byteOffset=len(binary),byteLength=data.nbytes))
        binary.extend(data.tobytes())
        binary.extend(b'\0' * (-len(binary)%4))
    name = 'SM_HarborWater'
    model = dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[0])],
                 nodes=[dict(mesh=0,name=name)], meshes=[dict(name=name,primitives=[
                     dict(attributes=dict(POSITION=0,NORMAL=1,TEXCOORD_0=3),indices=2,material=0)])],
                 materials=[dict(name='WaterSurface')],
                 buffers=[dict(byteLength=len(binary))],bufferViews=views,accessors=[
                     dict(bufferView=0,componentType=5126,type='VEC3',count=len(pts),
                          min=pts.min(0).tolist(),max=pts.max(0).tolist()),
                     dict(bufferView=1,componentType=5126,type='VEC3',count=len(norm)),
                     dict(bufferView=2,componentType=5123,type='SCALAR',count=len(idx)),
                     dict(bufferView=3,componentType=5126,type='VEC2',count=len(pts))])
    header = json.dumps(model,separators=(',',':')).encode()
    header += b' ' * (-len(header)%4)
    result = struct.pack('<4sIII4s',b'glTF',2,28+len(header)+len(binary),len(header),b'JSON')
    (HERE/(name+'.glb')).write_bytes(result+header+struct.pack('<I4s',len(binary),b'BIN\0')+binary)


if __name__ == '__main__':
    bake_waves()
    bake_ferry()
    bake_sheet()
