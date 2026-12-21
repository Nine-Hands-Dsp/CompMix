#!/usr/bin/env python3
"""Recompose l'extension « Graph » à partir des calques et de layout.json, puis compare au rendu de référence.
Usage : python3 recompose_check.py [dossier_assets] [reference.png] [sortie.png]   (Pillow, NumPy)"""
import sys, json, numpy as np
from PIL import Image
A=sys.argv[1] if len(sys.argv)>1 else '../assets'
REF=sys.argv[2] if len(sys.argv)>2 else '../reference/CompMix_Graph_Final_Reference_3600x1080.png'
OUT=sys.argv[3] if len(sys.argv)>3 else 'recomposed.png'
L=json.load(open(f'{A}/layout.json')); W,H=L['canvas']['width'],L['canvas']['height']
canvas=np.asarray(Image.open(f'{A}/Panel.png').convert('RGB')).astype(np.float32)/255.
def paste(img,x,y,sub=None):
    global canvas
    if sub: img=img.crop((sub[0],sub[1],sub[0]+sub[2],sub[1]+sub[3]))
    a=np.asarray(img.convert('RGBA')).astype(np.float32)/255.; h,w=a.shape[:2]
    x0,y0=max(x,0),max(y,0); x1,y1=min(x+w,W),min(y+h,H); a=a[y0-y:y1-y,x0-x:x1-x]
    al=a[...,3:4]; canvas[y0:y1,x0:x1]=canvas[y0:y1,x0:x1]*(1-al)+a[...,:3]*al
for s in L['screens']:                                    # base -> contenu d'exemple -> verre
    paste(Image.open(f"{A}/{s['base']}"),s['x'],s['y'])
    if 'example_content' in s: paste(Image.open(f"{A}/{s['example_content']}"),s['x'],s['y'])
    paste(Image.open(f"{A}/{s['glass']}"),s['x'],s['y'])
for k in L['knobs']:
    fr=k['frames']; n0=fr['frame_size']; r0,c0=divmod(fr['default_frame'],fr['columns'])
    paste(Image.open(f"{A}/{k['sprite']}"),k['sprite_x'],k['sprite_y'],(c0*n0,r0*n0,n0,n0))
    g=k['gauge']; n=g['frame_size']; paste(Image.open(f"{A}/{g['track']}"),g['x'],g['y'])
    r,c=divmod(g['default_frame'],g['columns']); paste(Image.open(f"{A}/{g['values']}"),g['x'],g['y'],(c*n,r*n,n,n))
for b in L['buttons']: paste(Image.open(f"{A}/{b['on'] if b['default']=='On' else b['off']}"),b['x'],b['y'])
out=(np.clip(canvas,0,1)*255+.5).astype(np.uint8); Image.fromarray(out).save(OUT)
ref=np.asarray(Image.open(REF).convert('RGB')).astype(np.int16); d=np.abs(out.astype(np.int16)-ref)
print('taille        :',out.shape[1],'x',out.shape[0]); print('écart moyen   : %.4f /255'%d.mean()); print('écart max     : %d /255'%d.max())
print('pixels > 4    : %d (%.5f %%)'%((d.max(-1)>4).sum(),100*(d.max(-1)>4).mean()))
