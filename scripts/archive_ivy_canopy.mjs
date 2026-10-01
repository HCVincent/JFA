import fs from 'node:fs/promises';
import path from 'node:path';
import {root,readJson,sourceFingerprint} from './lib/harness.mjs';
import {ivyVisualArtifacts} from './lib/ivy-visual-gate.mjs';
const s=await readJson(path.join(root,'.harness/ivy-canopy-state.json'));
const n=await readJson(path.join(root,'.harness/natural-skeleton-state.json'));
const fingerprint=await sourceFingerprint(),dst=path.join(root,'docs/evidence/ivy-canopy');
await fs.mkdir(dst,{recursive:true});
for(const key of ['audit','bake-reopen']){
 const r=s[key],result=await readJson(path.join(r.directory,'result.json'));
 const log=await fs.readFile(r.logPath,'utf8');
 if(r.sourceFingerprint!==fingerprint||result.exitCode!==0||result.timedOut||!log.includes('IVY_CANOPY_PREVIEW_COMPLETE PASS')||/ASSERT .*FAIL|Failed to compile Material|Fatal error/.test(log))throw Error('Failed/stale canopy '+key);
}
if(!s['bake-reopen'].comparison.passed||n.audit.sourceFingerprint!==fingerprint||n.regression.timeline.sourceFingerprint!==fingerprint)throw Error('Missing current bake/M1/legacy proof');
for(const name of ['canopy-front-317.png','canopy-front-911.png','canopy-front-2027.png','canopy-side-317.png','canopy-bare-317.png','canopy-cluster.png','canopy-hero.png','canopy-young.png','canopy-spatial-cleared.png','canopy-recovered.png','canopy-replanted.png','canopy-preview.txt','canopy-geometry.csv'])await fs.copyFile(path.join(s.audit.saved,name),path.join(dst,name));
await fs.copyFile(s.audit.logPath,path.join(dst,'runtime.log'));
await fs.copyFile(path.join(s['bake-reopen'].saved,'comparison.json'),path.join(dst,'bake-comparison.json'));
if(s.tests?.sourceFingerprint!==fingerprint)throw Error('Missing current real-RHI test run');
const testResult=await readJson(path.join(s.tests.directory,'result.json'));
if(testResult.exitCode!==0||testResult.timedOut||testResult.spawnError)throw Error('RHI process failed');
const tests=await readJson(path.join(s.tests.report,'index.json'));
if(tests.failed||tests.notRun||tests.inProcess||tests.succeeded!==22)throw Error('22 RHI tests not complete');
await fs.writeFile(path.join(dst,'automation-tests.json'),JSON.stringify(tests,null,2)+'\n');
const result={stage:'M2 canopy revision checkpoint; NOT M2 art/product acceptance',status:'in-progress',artTargetStatus:'not-achieved',sourceFingerprint:fingerprint,engine:'UE5.8.3 CL58210709 Win64 D3D12',
 currentChecks:[...((await fs.readFile(s.audit.logPath,'utf8')).matchAll(/LIVING_VINES_ASSERT .* PASS/g))].length,
 tests:22,M1Checks:n.audit.checks,legacyTimelineChecks:n.regression.timeline.checks,
 runs:s,legacy:n.regression,artifacts:await ivyVisualArtifacts(dst),
 limitations:['Four-support canopy visual validation and independent host/Cook remain pending','No general free hanging, reattachment or multi-support obstacle system','Leaf kit contains five photographed silhouettes plus a smaller curved young variant','Root/fork microdetail and close leaf overlaps remain art review items','2048 nodes per root is unchanged; dense generation can exhaust this budget','AI target is reference only; current pictures are actual UE captures'],
 failures:['First assets attempt used an unavailable Python property; corrected','PIL floodfill needed writable copy; source image unchanged','Initial canopy still produced leaf strings; revised sample allocation and shoot hierarchy','Continuous brush initially reset spatial fade; fixed and actual held-brush check added','Stone ORM initially used Linear Color instead of Masks; failed image rejected and material errors now hard-fail the runner','Unavailable SaveCurrentLevelAs API caused callback timeout; verified UE source and switched to EditorLoadingAndSavingUtils.save_map with finally cleanup']};
await fs.writeFile(path.join(dst,'checkpoint.json'),JSON.stringify(result,null,2)+'\n');
console.log('Archived unaccepted canopy checkpoint '+fingerprint);
