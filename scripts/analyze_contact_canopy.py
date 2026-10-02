"""Report measured geometry/occupancy; never infer art approval from numbers."""
import csv,json,math,sys
from pathlib import Path
from collections import Counter,defaultdict
directory=Path(sys.argv[1])
def rows(name):
    with (directory/name).open(encoding='utf-8-sig') as f:
        return [{k:float(v) for k,v in r.items()} for r in csv.DictReader(f)]
def distribution(values):
    a=sorted(values)
    return dict(count=len(a),min=a[0],p10=a[int((len(a)-1)*.1)],median=a[len(a)//2],p90=a[int((len(a)-1)*.9)],max=a[-1]) if a else None
nodes,leaves=rows('nodes.csv'),rows('leaves.csv')
report={'meaning':'Geometric diagnostics, not an art score. Leaf centers are transformed mesh bound centers; signed vertex depths use the nearest local support plane and include alpha-masked carrier vertices. Negative depths are not a count of visibly intersecting leaves. Wind/development are excluded from these CPU measurements.','layerBandsCm':[0,3,8,16,'more'],'surfaceTileCm':25,'fields':[]}
for seed in sorted({int(n['seed']) for n in nodes}):
    ns=[n for n in nodes if n['seed']==seed];ls=[l for l in leaves if l['seed']==seed]
    lookup={int(n['node']):n for n in ns};tiles=defaultdict(set);layers=Counter()
    for l in ls:
        d=l['center_depth_cm'];band='inside' if d<0 else '0-3' if d<3 else '3-8' if d<8 else '8-16' if d<16 else '16+'
        layers[band]+=1
        tiles[tuple(math.floor(l['support_'+k]/25) for k in 'xyz')].add(band)
    report['fields'].append(dict(seed=seed,nodes=len(ns),leaves=len(ls),roles=dict(Counter(['attached-axis','bearing','explorer'][int(n['role'])] for n in ns)),attached=sum(n['attached']==1 for n in ns),reattachments=sum(n['attached']==1 and n['parent'] in lookup and lookup[n['parent']]['attached']==0 for n in ns),unsupported=distribution([n['unsupported_cm'] for n in ns if not n['attached']]),stemGap=distribution([n['gap_cm'] for n in ns]),leafLength=distribution([l['length_cm'] for l in ls]),leafTint=distribution([l['tint'] for l in ls]),leafDepth=distribution([l['center_depth_cm'] for l in ls]),layers=dict(layers),occupiedSurfaceTiles=len(tiles),tilesWithMultipleDepthBands=sum(len(v-{'inside'})>=2 for v in tiles.values()),tilesWithThreeDepthBands=sum(len(v-{'inside'})>=3 for v in tiles.values()),attachmentErrorMax=max(l['attachment_error_cm'] for l in ls),leafVerticesBelowSupportPlane=sum(l['min_vertex_depth_cm']<-.2 for l in ls)))
perf=[]
with (directory/'performance.csv').open(encoding='utf-8-sig') as f:
    for row in csv.reader(f):
        if row and row[0].isdigit():perf.append([float(x) for x in row])
report['performance']={'context':'whole-frame during offscreen capture, with existing user editor open; not shipping FPS or a budget acceptance','samples':len(perf),'gpuMs':distribution([r[1] for r in perf]),'gameThreadMs':distribution([r[2] for r in perf]),'usedLocalBytes':distribution([r[3] for r in perf])}
(directory/'measurements.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(json.dumps(report,ensure_ascii=False))
