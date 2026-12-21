#!/usr/bin/env python3
"""Mesure, sur le rendu final, le centrage de l'ENCRE des textes (pas de leur boîte) sur l'élément auquel ils se rapportent.
Usage : python3 center_check.py [rendu.png]   (Pillow, NumPy)"""
import sys, numpy as np
from PIL import Image
p=sys.argv[1] if len(sys.argv)>1 else '../reference/CompMix_Graph_Final_Reference_3600x1080.png'
g=np.asarray(Image.open(p).convert('L')).astype(float)
def bc(x0,y0,x1,y1,thr):
    r=g[y0:y1,x0:x1]; yy,xx=np.where(r>thr); return x0+(xx.min()+xx.max()+1)/2, y0+(yy.min()+yy.max()+1)/2
print('--- libellés (cible = centre du potard ou du groupe de boutons) ---')
for n,x0,x1,tx in [('PEAK RED.',1040,1320,1178.76),('GAIN',1520,1660,1586.64),('MIX',1940,2060,1994.51),('MODE',2740,2900,2821.5),('PHASE',3180,3380,3274.5)]:
    cx,cy=bc(x0,983,x1,1011,120); print('%-10s x=%8.2f cible %8.2f écart %+5.2f px'%(n,cx,tx,cx-tx))
print('--- boutons (centre de la face 133 x 60) ---')
for n,bx in [('COMP',2679.5),('LIMIT',2830.5),('LIN',3132.5),('MIN',3283.5)]:
    cx,cy=bc(int(bx+10),898,int(bx+123),942,70); print('%-6s x %+5.2f px | y %+5.2f px'%(n,cx-(bx+66.5),cy-920.0))
