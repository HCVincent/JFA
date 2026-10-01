import fs from 'node:fs/promises';
import path from 'node:path';
import crypto from 'node:crypto';
import {ivyVisualDecision} from './lib/ivy-visual-gate.mjs';
import {root,readJson,sourceFingerprint,validateAutomation,config} from './lib/harness.mjs';
const dst=path.join(root,'docs/evidence/ivy-foliage');await fs.mkdir(dst,{recursive:true});
const state=await readJson(path.join(root,'.harness/ivy-foliage-state.json'));
const natural=await readJson(path.join(root,'.harness/natural-skeleton-state.json'));
const pf=await sourceFingerprint(),c=await config();
const runs={};
for(const k of ['build','tests','assets','reopen','audit','bake-reopen','regression','host','package']){
 const r=await readJson(path.join(state[k].directory,'result.json'));
 if(r.exitCode!==0||r.timedOut||r.spawnError||k!=='assets'&&state[k].sourceFingerprint!==pf)throw Error('Failed/stale '+k);
 runs[k]=r;
}
if(natural.audit.sourceFingerprint!==pf||natural.audit.checks<22)throw Error('Missing current M1 runtime regression');
runs.naturalRegression=await readJson(path.join(natural.audit.directory,'result.json'));
if(validateAutomation(await readJson(path.join(state.tests.report,'index.json')),c.requiredTestGroups)<22)throw Error('Actual test coverage missing');
for(const [key,r] of Object.entries({buildPlugin:state.host.installation.buildPlugin,hostBuild:state.host.installation.hostBuild,cook:state.package.installation})){
 const result=await readJson(path.join(r.directory,'result.json'));
 if(r.sourceFingerprint!==pf||result.exitCode!==0||result.timedOut||result.spawnError)throw Error('Failed independent '+key);
 runs[key]=result;
}
for(const k of ['audit','host','package'])if(state[k].checks<72)throw Error('Incomplete '+k);
const regression=[];let oldChecks=0;
for(const r of state.regression.oldMaps){
 const log=await fs.readFile(r.logPath,'utf8');const result=await readJson(path.join(r.directory,'result.json'));
 if(result.exitCode!==0||!/(?:LIVING_VINES_ASSERT|MYCELIUM_INPUT_ASSERT) .* PASS/.test(log)||/(?:LIVING_VINES_ASSERT|MYCELIUM_INPUT_ASSERT) .* FAIL/.test(log)||!log.includes('LogD3D12RHI'))throw Error('Old map failure');
 const checks=[...log.matchAll(/(?:LIVING_VINES_ASSERT|MYCELIUM_INPUT_ASSERT) .* PASS/g)].length;oldChecks+=checks;regression.push({...result,checks});
}
if(oldChecks<98||state.regression.timeline.checks<62||state.regression.timeline.sourceFingerprint!==pf)throw Error('Legacy regression incomplete');
runs.legacyTimeline=await readJson(path.join(state.regression.timeline.directory,'result.json'));
const copy=async(src,name)=>fs.copyFile(src,path.join(dst,name));
for(const f of await fs.readdir(state.audit.saved))if(/\.(png|csv|mp4)$/.test(f))await copy(path.join(state.audit.saved,f),f);
await fs.mkdir(path.join(dst,'unfold-frames'),{recursive:true});
for(const f of ['unfold-0000.png','unfold-0010.png','unfold-0020.png','unfold-0030.png','unfold-0040.png'])await copy(path.join(state.audit.saved,'frames',f),'unfold-frames/'+f);
for(const k of ['host','package']){
 await fs.mkdir(path.join(dst,k),{recursive:true});
 for(const f of ['CornerSide1.png','leaf-mature.png','backlit.png','saved-static-macro.png','geometry.csv','performance.csv','core-gpu.csv'])await copy(path.join(state[k].saved,f),k+'/'+f);
}
for(const stage of ['mature','mature-wide'])for(const view of ['dynamic','static','background'])await copy(path.join(state['bake-reopen'].saved,stage+'-'+view+'.png'),stage+'-'+view+'.png');
await copy(path.join(state['bake-reopen'].saved,'comparison.json'),'bake-comparison.json');
await copy(path.join(state.tests.report,'index.json'),'automation-tests.json');
for(const f of ['development-gpu.csv','spatial-life-gpu.csv','packed-stem-gpu.csv','gpu-growth.csv','gpu-jfa.csv','support-gpu.csv'])await copy(path.join(root,'Saved/JFA',f),f);
await copy(path.join(root,'.harness/ivy-foliage/texture-intake-selected.json'),'texture-intake.json');
await copy(path.join(root,'Saved/LivingVinesBake/comparison.json'),'legacy-bake-comparison.json');
const legacyBake=await readJson(path.join(root,'.harness/runs/2026-10-01T06-03-02-000Z-static-bake-create-28b0d86b/result.json'));
if(legacyBake.exitCode!==0||(await readJson(path.join(dst,'legacy-bake-comparison.json'))).rows.length!==5)throw Error('Missing legacy bake regression');
runs.legacyBake=legacyBake;
function csv(text){const rows=text.trim().split(/\r?\n/).map(s=>s.split(','));return rows.slice(1).map(r=>Object.fromEntries(rows[0].map((h,i)=>[h,Number(r[i])])))}
function stats(rows,key){const v=rows.map(r=>r[key]).filter(Number.isFinite).sort((a,b)=>a-b);return {count:v.length,p50:v[Math.floor((v.length-1)*.5)],p95:v[Math.floor((v.length-1)*.95)],max:v.at(-1)};}
const performance={scope:'M2 whole-frame diagnostic including screenshot/readback/save, shader warmup, edits, user editor PID4400 running; not M5 budget acceptance',units:{gpu_ms:'ms',game_thread_ms:'ms',vram_used_bytes:'bytes'}};
for(const k of ['audit','host','package']){
 const rows=csv(await fs.readFile(path.join(state[k].saved,'performance.csv'),'utf8'));
 if(rows.length<1000)throw Error('Missing performance frames');
 performance[k]=Object.fromEntries(['gpu_ms','game_thread_ms','vram_used_bytes','texture_bytes'].map(x=>[x,stats(rows,x)]));
}
await fs.writeFile(path.join(dst,'performance-summary.json'),JSON.stringify(performance,null,2)+'\n');
const snap=state.bake.snapshot,local=path.join(root,'Plugins/LivingVines/Content',snap.asset.slice('/LivingVines/'.length)+'.uasset'),bytes=await fs.readFile(local);
const previous=await readJson(path.join(dst,'acceptance.json')).catch(()=>null);
const review=await readJson(path.join(dst,'visual-decision.json')).catch(()=>null);
const visualArtifacts=[];
async function images(dir,prefix=''){
 for(const item of await fs.readdir(dir,{withFileTypes:true})){
  const file=path.join(dir,item.name),relative=prefix+item.name;
  if(item.isDirectory())await images(file,relative+'/');
  else if(/\.(png|mp4)$/.test(item.name))visualArtifacts.push({path:relative,sha256:crypto.createHash('sha256').update(await fs.readFile(file)).digest('hex')});
 }
}
await images(dst);
const decision=ivyVisualDecision(review,pf,visualArtifacts);
const acceptance={sourceFingerprint:pf,engine:'UE5.8.3 CL58210709 Win64 D3D12',passed:decision.passed,technicalValidation:{passed:true},visualAcceptance:decision,visualArtifacts,acceptanceHistory:previous?.acceptanceHistory??[],scope:'M2 technical archive, visual acceptance is separate: volumetric ivy foliage and micro development, selected real texture assets, editor/cold host/cooked rendering; full film art requires M3-M7 and user review',artTargetStatus:'not-achieved',runtimeChecks:{project:state.audit.checks,independentHost:state.host.checks,cooked:state.package.checks,M1:natural.audit.checks,legacyMaps:oldChecks,legacyTimeline:state.regression.timeline.checks},tests:22,oldMaps:regression,runs,bakeReopenComparison:state['bake-reopen'].comparison,snapshot:{...snap,currentFile:local,size:bytes.length,sha256:crypto.createHash('sha256').update(bytes).digest('hex'),originalCaptureSourceFingerprint:state.bake.sourceFingerprint,relocation:state['relocate-snapshot'],coldReopenCurrent:true},visualReview:'visual-review.md',performance:'performance-summary.json',limitations:['No distinct measured backface/thickness texture; transmission derives photographed color, backlighting still requires final art work','Attached ledge preset only; Free/Reattached remains M3','Bare diagnostic fork is not a watertight junction; full art not accepted','No M5 frame budget claim; old user editor is still running'],failures:['Failed atlas sampler/alpha channel and lobe contour prototypes preserved under .harness; fixed, not shipped','Bake capture initially fell back to default material; EnsureIsComplete added and strict oracle retained','Wide bake first failed .96 IoU; compared explicit LOD0 with auto LOD and moving neighbors, then froze source/neighbor and matched LOD0 capture only','Snapshot initially interfered with three legacy bake fixtures; relocated new asset, no old test relaxation','First independent host cold snapshot was gray although numeric audit passed; added explicit material completion before real draw and reran current source pipeline','Earlier source-mutated BuildPlugin rejected as stale; current installation proof requires identical fingerprint']};
await fs.writeFile(path.join(dst,'acceptance.json'),JSON.stringify(acceptance,null,2)+'\n');
console.log('ARCHIVED M2 evidence '+pf);
