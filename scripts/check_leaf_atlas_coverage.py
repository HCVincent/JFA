"""Measure atlas contamination inside the actual conservative blade UV footprint."""
import json, math, os
import numpy as np
from PIL import Image, ImageDraw

a=np.asarray(Image.open('Saved/IvyFoliage/TextureReview/T_Ivy_CA.png'))
profiles=json.load(open('scripts/data/ivy-leaf-profiles.json'))
results=[]
for p in profiles:
    selected=Image.fromarray((a[:,:,3]>127).astype('uint8')*255).copy()
    ImageDraw.floodfill(selected,tuple(p['base']),128)
    component=np.asarray(selected)==128
    for lod,L in enumerate([28,16,8]):
        s=np.array(p['sections']);lo=[];hi=[]
        for i in range(L+1):
            center=math.floor((1-i/L)*(len(s)-1)+.5);span=math.ceil(len(s)/L)
            rows=s[max(0,center-span):min(len(s),center+span+1)]
            y=p['max_y']+(p['min_y']-p['max_y'])*i/L
            lo.append((float(rows[:,0].min()),y));hi.append((float(rows[:,1].max()),y))
        footprint=Image.new('L',(4096,4096));ImageDraw.Draw(footprint).polygon(lo+hi[::-1],fill=255)
        covered=np.asarray(footprint)>0
        stray=covered&(a[:,:,3]>127)&~component
        yy,xx=np.where(stray)
        guard=np.ones(covered.shape,dtype=bool)
        if p['name']=='small':guard[1861:1890,1514:1571]=False
        remaining=int((stray&guard).sum());lost=int((component&~guard).sum())
        uncovered=int((component&~covered).sum())
        row=dict(variant=p['name'],lod=lod,foreignAlphaPixels=len(xx),foreignBounds=[int(xx.min()),int(yy.min()),int(xx.max()),int(yy.max())] if len(xx) else [],remainingForeign=remaining,lostBladeAlpha=lost,uncoveredBladeAlpha=uncovered)
        results.append(row);print(json.dumps(row))
        assert remaining==0 and lost==0 and uncovered==0,(p['name'],lod)
os.makedirs('.harness/climbing',exist_ok=True)
with open('.harness/climbing/atlas-coverage.json','w') as f:json.dump(dict(alphaThreshold=127,rows=results,passed=True),f,indent=2)
