"""Read source alpha into geometric cross sections; do not edit the source images."""
import json,os
import numpy as np
from PIL import Image,ImageDraw
a=np.asarray(Image.open('Saved/IvyFoliage/TextureReview/T_Ivy_CA.png'))
# Inspected photographed green leaves. Pixel coordinates refer to the full 4K atlas.
leaves=[('long', (5,35,1110,1390),(510,1190),9.8),
        ('round',(1110,80,2045,1010),(1575,808),8.2),
        ('broad',(5,1350,1210,2610),(535,2410),10.8),
        ('small',(1120,1030,2100,1940),(1535,1660),7.4),
        ('fresh',(5,2580,1100,3830),(558,3570),8.8)]
result=[]
for index,(name,(x0,y0,x1,y1),base,size) in enumerate(leaves):
 mask=a[y0:y1,x0:x1,3]>127
 component=Image.fromarray((mask*255).astype('uint8')).copy()
 seed=(base[0]-x0,base[1]-y0)
 assert mask[seed[1],seed[0]],(name,'attachment must lie in the photographed leaf')
 ImageDraw.floodfill(component,seed,128)
 mask=np.asarray(component)==128
 ys,xs=np.where(mask)
 assert len(xs)>1000
 low,high=int(ys.min()+y0),int(ys.max()+y0)
 rows=[]
 for y in np.linspace(low,high,65):
  # Envelope adjacent rows; alpha clips the conservative margin in the shader.
  yy=int(y);patch=mask[max(0,yy-y0-10):min(y1-y0,yy-y0+11),:]
  xx=np.where(patch)[1]
  rows.append([int(xx.min()+x0-8),int(xx.max()+x0+8)])
 result.append(dict(name=name,variant=index,base=list(base),tip_y=low,min_y=low-2,max_y=high+2,sections=rows,blade_length=size))
os.makedirs('.harness/ivy-canopy',exist_ok=True)
with open('.harness/ivy-canopy/leaf-profiles.json','w') as f:json.dump(result,f,indent=2)
print([(r['name'],r['min_y'],r['max_y'],r['base']) for r in result])
