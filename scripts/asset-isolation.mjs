import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,runLogged,sourceFingerprint} from './lib/harness.mjs';
const c=await config(),script=process.argv[2]??'inspect_crazy_assets.py';
if(script==='capture'||script==='scene-capture'){
 const scene=script==='scene-capture';
 const before=await sourceFingerprint(),started=Date.now();
 const sceneMap=process.env.IVY_SCENE_MAP??'/Game/Diagnostics/CrazyIvy/LV_CrazyIvyLivingVinesAdaptive';
 const r=await runLogged('asset-isolation-'+script,path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),[path.join(root,c.uproject),scene?sceneMap:'/LivingVines/Examples/CinematicStudy/LV_ClimbingCanopy','-game','-LivingVinesAudit','-IvyFoliageAudit','-IvyAssetIsolation',...(scene?['-IvyReferenceScene']:[]),'-RenderOffscreen','-d3d12','-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'],{timeoutMs:360000});
 const log=await fs.readFile(r.logPath,'utf8');
 if(!log.includes('IVY_ASSET_ISOLATION_COMPLETE PASS')||/LIVING_VINES_ASSERT .* FAIL|Failed to compile Material|Fatal error/.test(log)||!log.includes('LogD3D12RHI'))throw Error('Asset isolation failed '+r.logPath);
 if(await sourceFingerprint()!==before)throw Error('Product changed during read-only asset comparison');
 r.artifacts=path.join(r.directory,'artifacts');await fs.mkdir(r.artifacts,{recursive:true});
 const names=['original','reference'].flatMap(p=>['front-317','front-911','front-2027','side-317','cluster'].map(v=>p+'-'+v+'.png')).concat(['reference-leaf-and-bark-cluster.png','reference-leaf-and-bark-front-317.png','report.txt','geometry.csv']);
 for(const name of names){const from=path.join(root,'Saved/IvyAssetIsolation',scene?'scene':'',name);if((await fs.stat(from)).mtimeMs<started)throw Error('Stale comparison '+name);await fs.copyFile(from,path.join(r.artifacts,name));}
 r.sourceFingerprint=before;await fs.writeFile(path.join(root,'.harness/asset-isolation-'+script+'.json'),JSON.stringify(r,null,2)+'\n');console.log(JSON.stringify(r,null,2));
 process.exit(0);
}
if(!/^[a-z_]+\.py$/.test(script))throw Error('Expected script basename');
const r=await runLogged('asset-isolation-'+script,path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),[path.join(root,c.uproject),'-ExecutePythonScript='+path.join(root,'scripts',script),'-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'],{timeoutMs:360000});
const log=await fs.readFile(r.logPath,'utf8');if(/LogPython: Error|Fatal error|Failed to compile Material/.test(log)||!log.includes('LogD3D12RHI'))throw Error('Diagnostic failed '+r.logPath);
const markers={'create_crazy_scene_comparison.py':'CRAZY_SCENE_COMPARISON_PASS','inspect_crazy_assets.py':'CRAZY_ASSET_INSPECTION_PASS','inspect_crazy_scene.py':'CRAZY_SCENE_INSPECT_PASS','create_exploring_study.py':'EXPLORING_STUDY_PASS','create_exploring_neutral.py':'EXPLORING_NEUTRAL_PASS'};
if(!markers[script]||!log.includes(markers[script]))throw Error('Missing diagnostic completion marker '+r.logPath);
console.log(JSON.stringify(r,null,2));
