import fs from 'node:fs/promises';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {root,config,runLogged,sourceFingerprint,readJson} from './lib/harness.mjs';
import {ivyVisualArtifacts,ivyVisualDecision} from './lib/ivy-visual-gate.mjs';
import {ue} from './ue.mjs';
const mode=process.argv[2],c=await config(),before=await sourceFingerprint(),started=Date.now();
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
const names=[317,911,2027].flatMap(s=>['front','side','bare-front','bare-side'].map(v=>`${s}-${v}.png`)).concat(['cluster.png','cluster-side.png','cluster-bare-front.png','cluster-bare-side.png','root.png','nodes.csv','leaves.csv','leaf-kit.csv','performance.csv','core-gpu.csv','report.txt']);
if(['build','tests'].includes(mode)){
 const r=await ue(mode==='tests'?'test':'build',process.argv.slice(3));
 if(await sourceFingerprint()!==before)throw Error('Product changed during contact '+mode);
 r.sourceFingerprint=before;await fs.writeFile(path.join(root,'.harness/contact-'+mode+'.json'),JSON.stringify(r,null,2)+'\n');process.exit(0);
}
if(mode==='verify'){
 const dir=path.join(root,'docs/evidence/ivy-contact');const proof=await readJson(path.join(dir,'checkpoint.json'));
 if(proof.sourceFingerprint!==before||!proof.technicalPassed)throw Error('Contact rework lacks current technical evidence');
 for(const key of ['build','tests','capture','runtime','bakeReopen','legacy']){
  const record=proof.runs?.[key];if(!record||record.sourceFingerprint!==before)throw Error('Missing/stale contact '+key);
  const result=await readJson(path.join(dir,record.directory,'result.json'));
  if(result.exitCode!==0||result.timedOut||result.spawnError)throw Error('Failed contact '+key);
  const log=await fs.readFile(path.join(dir,record.directory,'output.log'),'utf8');
  if(key!=='build'&&!log.includes('LogD3D12RHI'))throw Error('Contact evidence did not use actual D3D12: '+key);
  if(/LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Contact runtime failure '+key);
  const marker=key==='capture'?'CONTACT_CANOPY_CAPTURE_COMPLETE PASS':['runtime','bakeReopen','legacy'].includes(key)?'IVY_CANOPY_PREVIEW_COMPLETE PASS':key==='tests'?'Automation Test Queue Empty 27 tests performed.':'Result: Succeeded';
  if(!log.includes(marker))throw Error('Incomplete contact '+key);
 }
 const tests=await readJson(path.join(dir,'tests/index.json'));
 if(tests.failed!==0||tests.succeeded<27||!tests.tests.some(t=>t.fullTestPath==='JFA.Cinematic.ContactGravityReattachment'&&t.state==='Success'))throw Error('Contact test coverage incomplete');
 const parity=await readJson(path.join(dir,'bake/comparison.json'));
 if(!parity.passed||parity.rows.length!==2||parity.thresholds.minimumIoU!==.96||parity.thresholds.maximumForegroundColorMAE255!==4)throw Error('Contact cold bake parity failed');
 if(!proof.artifacts?.length)throw Error('Missing contact artifact hashes');
 for(const a of proof.artifacts){const hash=createHash('sha256').update(await fs.readFile(path.join(dir,a.path))).digest('hex');if(hash!==a.sha256)throw Error('Changed contact evidence '+a.path);}
 for(const name of names)await fs.access(path.join(dir,'capture',name));
 const decision=ivyVisualDecision(await readJson(path.join(dir,'visual-decision.json')),before,await ivyVisualArtifacts(dir));
 if(!decision.passed)throw Error('Contact art review: '+decision.reason);
 console.log('PASS contact rework; overall M2 still requires its host/Cook/regression gates');process.exit(0);
}
if(!['create','create-neutral','capture'].includes(mode))throw Error('contact-canopy.mjs create|create-neutral|capture|verify; runtime/bake: leaf-study.mjs whole-audit|bake|bake-reopen --contact');
const create=mode.startsWith('create');
const args=create?['-ExecutePythonScript='+path.join(root,'scripts/create_contact_canopy.py'),...(mode==='create-neutral'?['-ContactNeutral']:[])]:[
 '/Game/Diagnostics/CrazyIvy/LV_ContactIvy','-game','-LivingVinesAudit','-IvyFoliageAudit','-ContactCanopyCapture',
 '-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080'];
const r=await runLogged('contact-'+mode,path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),[path.join(root,c.uproject),...args,...common],{timeoutMs:600000});
const log=await fs.readFile(r.logPath,'utf8');
if(!log.includes(create?'CONTACT_CANOPY_ASSETS_PASS':'CONTACT_CANOPY_CAPTURE_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/LogPython: Error|LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Contact operation failed '+r.logPath);
if(!create){
 if(await sourceFingerprint()!==before)throw Error('Product changed during contact capture');
 r.artifacts=path.join(r.directory,'artifacts');await fs.mkdir(r.artifacts,{recursive:true});
 for(const name of names){const file=path.join(root,'Saved/ContactCanopy',name);if((await fs.stat(file)).mtimeMs<started)throw Error('Missing/freshness failure '+file);await fs.copyFile(file,path.join(r.artifacts,name));}
}
r.sourceFingerprint=await sourceFingerprint();await fs.writeFile(path.join(root,'.harness/contact-'+mode+'.json'),JSON.stringify(r,null,2)+'\n');console.log(JSON.stringify(r,null,2));
