import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,readJson,exists,runLogged,sourceFingerprint,validateAutomation} from './lib/harness.mjs';
import {ue} from './ue.mjs';
const mode=process.argv[2],c=await config(),stateFile=path.join(root,'.harness/natural-skeleton-state.json');
let state=await exists(stateFile)?await readJson(stateFile):{};
const before=await sourceFingerprint();
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
const editor=path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),project=path.join(root,c.uproject);
const images=['CornerFront1','CornerSide1','WindowFront1','WindowSide1','CylinderFront1','CylinderSide1','ArchFront1','ArchSide1','root-macro','fork-macro','root-side-macro','legacy-gallery','continuous-gallery','cleared','replant'].map(x=>x+'.png');
if(mode==='build'||mode==='tests')state[mode]=await ue(mode==='build'?'build':'test',mode==='build'?[process.argv[3]??'--suffix=73118']:[]);
else if(mode==='regression'){
 const runs=[];for(const k of ['input-audit','art-input','cinema-input','surface-input'])runs.push(await ue(k));
 const timeline=await runLogged('natural-legacy-timeline',process.execPath,['scripts/timeline.mjs','audit']);
 const prior=await readJson(path.join(root,'.harness/timeline-state.json'));
 if(prior.audit.sourceFingerprint!==before||prior.audit.checks<62)throw Error('Legacy timeline regression missing/stale');
 state.regression={...timeline,oldMaps:runs,timeline:prior.audit};
}
else if(mode==='assets'||mode==='reopen'){
 const r=await runLogged('natural-skeleton-'+mode,editor,[project,'-ExecutePythonScript='+path.join(root,mode==='assets'?'scripts/create_natural_skeleton.py':'scripts/check_natural_skeleton.py'),...common]);
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes(mode==='assets'?'NATURAL_SKELETON_ASSETS_PASS':'NATURAL_SKELETON_REOPEN_PASS')||/LogPython: Error|Fatal error|Failed to compile Material/.test(log))throw Error('Natural editor operation failed '+r.logPath);state[mode]=r;
}else if(mode==='audit'){
 const dir=path.join(root,'Saved/NaturalSkeleton');await fs.mkdir(dir,{recursive:true});
 for(const f of [...images,'audit.txt','geometry.csv','performance.csv','frame-gpu.csv','growth.mp4'])await fs.rm(path.join(dir,f),{force:true});
 const r=await runLogged('natural-skeleton-audit',editor,[project,'/LivingVines/Examples/CinematicStudy/LV_NaturalSkeleton','-game','-LivingVinesAudit','-LivingVinesCinematicStudy','-NaturalSkeletonAudit','-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080',...common],{timeoutMs:300000});
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('CINEMATIC_STUDY_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/LIVING_VINES_ASSERT .*FAIL|Fatal error|LogPCG: Error/.test(log))throw Error('Natural runtime failed '+r.logPath);
 for(const f of images)if(!await exists(path.join(dir,f)))throw Error('Missing actual natural image '+f);
 await runLogged('natural-skeleton-video',path.join(root,'.harness/video-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe'),['-y','-framerate','6','-i',path.join(dir,'frames/growth-%04d.png'),'-c:v','libx264','-pix_fmt','yuv420p','-crf','19',path.join(dir,'growth.mp4')]);
 const saved=path.join(r.directory,'artifacts');await fs.cp(dir,saved,{recursive:true});state.audit={...r,saved,checks:[...log.matchAll(/LIVING_VINES_ASSERT .* PASS/g)].length};
}else if(mode==='verify'){
 for(const k of ['build','tests','assets','reopen','audit','regression']){if(!state[k])throw Error('Missing natural '+k);const r=await readJson(path.join(state[k].directory,'result.json'));if(r.exitCode!==0||r.timedOut||k!=='assets'&&state[k].sourceFingerprint!==before)throw Error('Failed/stale natural '+k);}
 if(state.regression.oldMaps.length!==4||state.regression.timeline.checks<62)throw Error('Missing legacy map/record regression');
 for(const r of state.regression.oldMaps){const result=await readJson(path.join(r.directory,'result.json'));if(result.exitCode!==0||result.timedOut)throw Error('Failed legacy map '+r.directory);}
 if(validateAutomation(await readJson(path.join(state.tests.report,'index.json')),[...c.requiredTestGroups,'JFA.Cinematic'])<21||state.audit.checks<22)throw Error('Missing natural assertions');
 // Full M1 requires the separate close-up/fork and visual acceptance report;
 // running the current diagnostic does not manufacture that evidence.
 const acceptance=await readJson(path.join(root,'docs/evidence/natural-skeleton/acceptance.json'));
 if(!acceptance.passed||acceptance.sourceFingerprint!==before)throw Error('Natural skeleton visual/fork acceptance incomplete');
 for(const f of [...images,'growth.mp4','visual-review.md','performance.csv'])if(!await exists(path.join(root,'docs/evidence/natural-skeleton',f)))throw Error('Missing archived natural evidence '+f);
 console.log('PASS natural skeleton behaviour, GPU regression and actual art/fork acceptance');
}else throw Error('build|tests|assets|reopen|audit|regression|verify');
if(mode!=='verify'){const after=await sourceFingerprint();if(mode!=='assets'&&after!==before)throw Error('Inputs changed during natural '+mode);state[mode].sourceFingerprint=after;await fs.writeFile(stateFile,JSON.stringify(state,null,2)+'\n');}
