import fs from 'node:fs/promises';
import path from 'node:path';
import {root,readJson,sourceFingerprint} from './lib/harness.mjs';
const dst=path.join(root,'docs/evidence/ivy-climbing');await fs.mkdir(dst,{recursive:true});
const result={date:'2026-10-02',engineVersion:'5.8.3',artAccepted:false,status:'M2 in progress',sourceFingerprint:await sourceFingerprint(),runs:{},limits:[
 'This revision has not passed independent-host/Cook validation; earlier package evidence belongs to older source.',
 'Center separation is local to one root, not a leaf-triangle collision solution.',
 'Cylinder coverage is one-sided and arch morphology remains weak. Hollow tube and blue preview are not implemented.',
 'Cold-reopen snapshot counters in the audit are unpopulated zeros. Actual geometry counts come from the bake run; image parity is measured independently.',
 'Raw frame timings include screenshot/readback and concurrent editor overhead; no performance-budget acceptance.'
]};
for(const mode of ['capture','whole-audit','bake','bake-reopen','supports','video']){
 const r=await readJson(path.join(root,'.harness/climbing-study-'+mode+'.json'));
 const actual=await readJson(path.join(r.directory,'result.json'));if(actual.exitCode!==0||actual.timedOut)throw Error(mode+' failed');
 const log=await fs.readFile(r.logPath,'utf8');
 r.checks=[...log.matchAll(/LIVING_VINES_ASSERT .* PASS/g)].length;
 r.exitCode=actual.exitCode;r.command=[actual.executable,...actual.args];
 const out=path.join(dst,mode);await fs.mkdir(out,{recursive:true});
 for(const f of await fs.readdir(r.artifacts))await fs.copyFile(path.join(r.artifacts,f),path.join(out,f));
 await fs.copyFile(r.logPath,path.join(out,'output.log'));
 await fs.copyFile(path.join(r.directory,'result.json'),path.join(out,'result.json'));
 result.runs[mode]=r;
}
for(const [name,dir,expected] of [
 ['build','2026-10-01T17-49-41-394Z-build-7337800b',0],
 ['tests','2026-10-01T17-50-40-551Z-test-57606a60',0],
 ['legacy-canopy','2026-10-01T17-57-57-368Z-ivy-canopy-audit-1848792a',0],
 ['failed-test-fixture','2026-10-01T17-48-15-507Z-test-c6a8c528',3]]){
 const folder=path.join(root,'.harness/runs',dir),r=await readJson(path.join(folder,'result.json'));if(r.exitCode!==expected)throw Error(name+' unexpected exit');
 result.runs[name]=r;await fs.copyFile(path.join(folder,'output.log'),path.join(dst,name+'.log'));
}
await fs.copyFile(path.join(root,'.harness/reports/1790877040550-JFA-/index.json'),path.join(dst,'automation.json'));
await fs.copyFile(path.join(root,'.harness/climbing/atlas-coverage.json'),path.join(dst,'atlas-coverage.json'));
for(const [name,dir,files] of [
 ['separation-0','2026-10-01T16-43-45-963Z-climbing-study-whole-84fa97ef',['canopy-front-317.png','canopy-geometry.csv']],
 ['separation-08','2026-10-01T17-29-06-076Z-climbing-study-whole-audit-2e8feb8d',['canopy-front-317.png','canopy-geometry.csv']],
 ['before-atlas-fix','2026-10-01T16-54-29-382Z-climbing-study-capture-2c23484a',['leaf-face.png']]]){
 const folder=path.join(root,'.harness/runs',dir),out=path.join(dst,name);await fs.mkdir(out,{recursive:true});
 for(const f of files)await fs.copyFile(path.join(folder,'artifacts',f),path.join(out,f));
 await fs.copyFile(path.join(folder,'result.json'),path.join(out,'result.json'));
}
result.failures=[{run:'failed-test-fixture',reason:'Test cleared the attractor array without rebuilding bucket indices. Fixed fixture by marking attractors served instead; unchanged assertions passed in the subsequent 23-test run.'}];
await fs.writeFile(path.join(dst,'checkpoint.json'),JSON.stringify(result,null,2)+'\n');
const features=await readJson(path.join(root,'feature_list.json')),f=features.features.find(x=>x.id==='feat-025');
const evidence='docs/evidence/ivy-climbing/checkpoint.json';
if(!f.evidence.some(e=>e.path===evidence))f.evidence.push({kind:'visual',path:evidence,summary:'Unaccepted climbing revision: lateral uplift, sparse exploring tips, root-local blade-center separation, sculpted V2 leaf kit and measured atlas-island fix. 23 real-RHI tests, 14 small-branch, 32 whole-plant, 59 support, 9 video and 29 legacy checks; strict cold bake image parity. Cinematic art not achieved.'});
features.planning.updated='2026-10-02';features.planning.climbingStudy='docs/IVY-CLIMBING-STUDY.md';
await fs.writeFile(path.join(root,'feature_list.json'),JSON.stringify(features,null,2)+'\n');
console.log(JSON.stringify({sourceFingerprint:result.sourceFingerprint,runs:Object.fromEntries(Object.entries(result.runs).map(([k,v])=>[k,{exitCode:v.exitCode,checks:v.checks}]))},null,2));
