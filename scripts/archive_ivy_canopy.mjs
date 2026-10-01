import fs from 'node:fs/promises';
import path from 'node:path';
import {root,readJson,sourceFingerprint} from './lib/harness.mjs';
import {ivyVisualArtifacts} from './lib/ivy-visual-gate.mjs';
const s=await readJson(path.join(root,'.harness/ivy-canopy-state.json'));
const n=await readJson(path.join(root,'.harness/natural-skeleton-state.json'));
const fingerprint=await sourceFingerprint(),dst=path.join(root,'docs/evidence/ivy-canopy');
await fs.mkdir(dst,{recursive:true});
for(const key of ['audit','bake-reopen','supports','video','host-audit','host-supports','package-audit','package-supports']){
 const r=s[key],result=await readJson(path.join(r.directory,'result.json'));
 const log=await fs.readFile(r.logPath,'utf8');
 const marker=key.includes('supports')?'IVY_CANOPY_SUPPORTS_COMPLETE PASS':key==='video'?'IVY_CANOPY_VIDEO_COMPLETE PASS':'IVY_CANOPY_PREVIEW_COMPLETE PASS';
 if(r.sourceFingerprint!==fingerprint||result.exitCode!==0||result.timedOut||result.spawnError||!log.includes(marker)||!log.includes('LogD3D12RHI')||/ASSERT .*FAIL|Failed to compile Material|Fatal error/.test(log))throw Error('Failed/stale canopy '+key);
}
for(const r of [s.build,s.host.installation.buildPlugin,s.host.installation.hostBuild,s.package.installation.packageHost]){
 const outcome=await readJson(path.join(r.directory,'result.json'));
 if(r.sourceFingerprint!==fingerprint||outcome.exitCode!==0||outcome.timedOut||outcome.spawnError)throw Error('Missing current build or independent install');
}
if(!s['bake-reopen'].comparison.passed||s['bake-reopen'].comparison.rows.length!==2||n.audit.sourceFingerprint!==fingerprint||n.regression.timeline.sourceFingerprint!==fingerprint)throw Error('Missing current two-view bake/M1/legacy proof');
for(const name of ['canopy-front-317.png','canopy-front-911.png','canopy-front-2027.png','canopy-side-317.png','canopy-bare-317.png','canopy-cluster.png','canopy-hero.png','canopy-young.png','canopy-spatial-cleared.png','canopy-recovered.png','canopy-replanted.png','canopy-preview.txt','canopy-geometry.csv'])await fs.copyFile(path.join(s.audit.saved,name),path.join(dst,name));
await fs.copyFile(s.audit.logPath,path.join(dst,'runtime.log'));
await fs.copyFile(path.join(s['bake-reopen'].saved,'comparison.json'),path.join(dst,'bake-comparison.json'));
for(const [key,folder] of [['supports','supports'],['host-audit','host'],['host-supports','host/supports'],['package-audit','cooked'],['package-supports','cooked/supports'],['bake-reopen','bake']]){
 const destination=path.join(dst,folder);await fs.mkdir(destination,{recursive:true});
 for(const name of await fs.readdir(s[key].saved))if(/\.(png|csv|txt|json)$/.test(name))await fs.copyFile(path.join(s[key].saved,name),path.join(destination,name));
 await fs.copyFile(s[key].logPath,path.join(destination,'runtime.log'));
}
for(const name of ['unfold.mp4','growth.mp4','canopy-video.txt'])await fs.copyFile(path.join(s.video.saved,name),path.join(dst,name));
await fs.mkdir(path.join(dst,'unfold-frames'),{recursive:true});
for(const i of [0,10,20,30,40]){const name='unfold-'+String(i).padStart(4,'0')+'.png';await fs.copyFile(path.join(s.video.saved,'frames',name),path.join(dst,'unfold-frames',name));}
for(const name of ['canopy-performance.csv','canopy-core-gpu.csv'])await fs.copyFile(path.join(s.audit.saved,name),path.join(dst,name));
const performance={scope:'Whole-frame diagnostic in benchmark capture, including screenshot/readback/edit overhead and the existing user editor; not an M5 performance-budget acceptance.',environments:{}};
for(const key of ['audit','supports','host-audit','host-supports','package-audit','package-supports']){
 const lines=(await fs.readFile(path.join(s[key].saved,'canopy-performance.csv'),'utf8')).trim().split(/\r?\n/);const header=lines.shift().split(',');
 const rows=lines.map(x=>x.split(',').map(Number));if(rows.length<1000)throw Error('Missing performance samples '+key);
 performance.environments[key]=Object.fromEntries(['gpu_ms','game_thread_ms','vram_used_bytes','texture_bytes'].map(name=>{const values=rows.map(x=>x[header.indexOf(name)]).filter(Number.isFinite).sort((a,b)=>a-b);return [name,{count:values.length,p50:values[Math.floor((values.length-1)*.5)],p95:values[Math.floor((values.length-1)*.95)],max:values.at(-1)}];}));
}
await fs.writeFile(path.join(dst,'performance-summary.json'),JSON.stringify(performance,null,2)+'\n');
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
 technicalValidation:{project:true,fourSupports:true,independentHost:true,cookedRuntime:true,twoViewColdBake:true,growthAndUnfoldVideos:true},
 limitations:['M2 remains in progress: upright whole-plant habit, dark leaf overlaps and fork closeups still need art refinement and user review','No general free hanging, reattachment or multi-support obstacle system','Leaf kit contains five photographed silhouettes plus a smaller curved young variant','Support gallery remains a neutral diagnostic fixture, not a finished film environment','2048 nodes per root is unchanged; dense generation can exhaust this budget','AI target is reference only; current pictures are actual UE captures'],
 failures:['First assets attempt used an unavailable Python property; corrected','PIL floodfill needed writable copy; source image unchanged','Initial canopy still produced leaf strings; revised sample allocation and shoot hierarchy','Continuous brush initially reset spatial fade; fixed and actual held-brush check added','Stone ORM initially used Linear Color instead of Masks; failed image rejected and material errors now hard-fail the runner','Unavailable SaveCurrentLevelAs API caused callback timeout; verified UE source and switched to EditorLoadingAndSavingUtils.save_map with finally cleanup','SaveMap did not switch the active editor map, so initial neutral-labelled captures incorrectly used stone; fixed by loading the copy explicitly and asserting the neutral material in actual cold runtime','Four-support audit build initially shadowed AActor.Tags; variable renamed and rebuilt']};
result.morphologyRevision={previousCommit:'2502bc1',comparison:'previous-shape/provenance.json',changes:['Persistent 8–16 sample turns and weaker straightening for canopy axes','Short bearing side axes mixed with longer scaffold branches and corresponding bud intervals'],unchanged:['300cm fixture, three seeds, cameras, lighting, leaf size and preset','2048 nodes per root','Legacy/NaturalSurface generation when NaturalCanopy is disabled']};
result.limitations[0]='M2 remains in progress: improved curved axes and distinct branch roles, but dark leaf overlaps, segmented fork closeups and sparse cylindrical coverage still need art refinement and user review';
result.failures.push('BuildPlugin initially exhausted D: by copying accumulated binaries; failed output retained, inactive Intermediate files losslessly NTFS-compressed and subsequent source-only validation staged on C: via JFA_VALIDATION_ROOT. Generated state recovered and writes made atomic.',
 'Independent cold hero capture initially sampled a low stone mip after a late material switch; audit now requests resident mips and completes streaming before capture. Earlier passing behavior assertions were not proof of matching texture quality.');
await fs.writeFile(path.join(dst,'checkpoint.json'),JSON.stringify(result,null,2)+'\n');
console.log('Archived unaccepted canopy checkpoint '+fingerprint);
