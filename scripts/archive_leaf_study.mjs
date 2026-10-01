import fs from 'node:fs/promises';
import path from 'node:path';
import {root,readJson,sourceFingerprint} from './lib/harness.mjs';
const dst=path.join(root,'docs/evidence/ivy-leaf-study');await fs.mkdir(dst,{recursive:true});
const result={date:'2026-10-02',engineVersion:'5.8.3',artAccepted:false,status:'M2 in progress',sourceFingerprint:await sourceFingerprint(),runs:{},limits:['No independent-host or Cook validation of this revision yet.','Blue skeleton preview and hollow-cylinder fixture are not implemented by this checkpoint.']};
for(const mode of ['capture','whole-audit','bake','bake-reopen']){
 const r=await readJson(path.join(root,'.harness/leaf-study-'+mode+'.json'));
 const actual=await readJson(path.join(r.directory,'result.json'));if(actual.exitCode!==0||actual.timedOut)throw Error(mode+' failed');
 const log=await fs.readFile(r.logPath,'utf8');
 r.checks=[...log.matchAll(/LIVING_VINES_ASSERT .* PASS/g)].length;
 r.exitCode=actual.exitCode;r.command=[actual.executable,...actual.args];
 if(mode==='capture'||mode==='whole-audit'){
  for(const f of await fs.readdir(r.artifacts))await fs.copyFile(path.join(r.artifacts,f),path.join(dst,f));
 }
 if(mode==='bake-reopen')await fs.copyFile(path.join(r.artifacts,'comparison.json'),path.join(dst,'cold-bake-comparison.json'));
 await fs.copyFile(r.logPath,path.join(dst,mode+'.log'));
 result.runs[mode]=r;
}
for(const [name,dir] of [['build','2026-10-01T14-56-44-777Z-build-2a8b16ca'],['tests','2026-10-01T15-18-55-798Z-test-8b3b173b'],['legacy-canopy','2026-10-01T15-19-54-175Z-ivy-canopy-audit-e03e0687']]){
 const folder=path.join(root,'.harness/runs',dir);const r=await readJson(path.join(folder,'result.json'));if(r.exitCode!==0)throw Error(name+' failed');
 result.runs[name]=r;await fs.copyFile(path.join(folder,'output.log'),path.join(dst,name+'.log'));
}
await fs.copyFile(path.join(root,'.harness/reports/1790867935797-JFA-/index.json'),path.join(dst,'automation.json'));
result.failures=[{run:'.harness/runs/2026-10-01T14-50-26-903Z-leaf-study-assets-911a9a71',exitCode:3,reason:'TArray rejected adding its own StateUV element by reference. Fixed by copying the coordinate before Add; next build/assets/capture passed.'},{run:'.harness/runs/2026-10-01T15-16-31-719Z-leaf-study-bake-1d2db4d2',reason:'UE bake succeeded; runner rejected its newly created asset as a fingerprint mutation. Bake mode now permits asset creation; cold reopen remains read-only.'}];
await fs.writeFile(path.join(dst,'checkpoint.json'),JSON.stringify(result,null,2)+'\n');
const features=await readJson(path.join(root,'feature_list.json')),f=features.features.find(x=>x.id==='feat-025');
const evidence='docs/evidence/ivy-leaf-study/checkpoint.json';
if(!f.evidence.some(e=>e.path===evidence))f.evidence.push({kind:'visual',path:evidence,summary:'Unaccepted organized foliage revision: explicit PCG mesh/tint identity, tip-specific leaf family, sculpted leaf pool, smooth render stems, small-branch and whole-plant real RHI review. Technical checks and cold bake passed; cinematic target remains unmet.'});
features.planning.updated='2026-10-02';features.planning.leafStudy='docs/IVY-LEAF-STUDY.md';
await fs.writeFile(path.join(root,'feature_list.json'),JSON.stringify(features,null,2)+'\n');
console.log(JSON.stringify({artAccepted:false,runs:Object.fromEntries(Object.entries(result.runs).map(([k,v])=>[k,{exitCode:v.exitCode,checks:v.checks}])),sourceFingerprint:result.sourceFingerprint},null,2));
