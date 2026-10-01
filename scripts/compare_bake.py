import sys,json,os
from PIL import Image
import numpy as np
folder=sys.argv[1]
rows=[]
for stage in sys.argv[2:] or ['early','mature','partial','mature-wide','partial-wide']:
 d=np.asarray(Image.open(os.path.join(folder,stage+'-dynamic.png')).convert('RGB'),dtype=np.int16)
 s=np.asarray(Image.open(os.path.join(folder,stage+'-static.png')).convert('RGB'),dtype=np.int16)
 b=np.asarray(Image.open(os.path.join(folder,stage+'-background.png')).convert('RGB'),dtype=np.int16)
 assert d.shape==s.shape==b.shape and d.shape[:2]==(1080,1920)
 dm=np.max(np.abs(d-b),axis=2)>8;sm=np.max(np.abs(s-b),axis=2)>8;u=dm|sm
 n=int(np.sum(u));assert n>1000,'Plant foreground too small for comparison'
 iou=float(np.sum(dm&sm)/n);mae=float(np.abs(d-s)[u].mean())
 rows.append(dict(stage=stage,foregroundPixels=n,silhouetteIoU=iou,foregroundColorMAE255=mae,passed=iou>=.96 and mae<=4))
result=dict(method='Plant/shadow foreground against same-camera hidden background; max-channel threshold 8/255; union mask',thresholds=dict(minimumForegroundPixels=1000,minimumIoU=.96,maximumForegroundColorMAE255=4),rows=rows,passed=all(x['passed'] for x in rows))
open(os.path.join(folder,'comparison.json'),'w',encoding='utf-8').write(json.dumps(result,indent=2))
print(json.dumps(result,indent=2))
sys.exit(0 if result['passed'] else 1)
