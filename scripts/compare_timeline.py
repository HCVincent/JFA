"""Fixed replay gate: same framing, complete actual GPU state, image MAE <= 1/255."""
import sys,json,pathlib
import numpy as np
from PIL import Image
p=pathlib.Path(sys.argv[1]);rows=[]
pairs=[('record-'+s,'replay-'+s) for s in ['young','mature','partial','recovered','empty','replant']]+[('record-mature','sequencer-mature'),('record-young','sequencer-young')]
for a,b in pairs:
 x=np.asarray(Image.open(p/(a+'.png')).convert('RGB'),dtype=np.float64)
 y=np.asarray(Image.open(p/(b+'.png')).convert('RGB'),dtype=np.float64)
 assert x.shape==y.shape and x.shape==(1080,1920,3),(a,b,x.shape,y.shape)
 d=np.abs(x-y);rows.append(dict(record=a,replay=b,meanAbsoluteError255=float(d.mean()),maximumChannelError255=float(d.max()),passed=bool(d.mean()<=1)))
r=dict(thresholds=dict(maximumWholeImageMAE255=1),rows=rows,passed=all(x['passed'] for x in rows))
(p/'comparison.json').write_text(json.dumps(r,indent=2));print(json.dumps(r,indent=2));assert r['passed']
