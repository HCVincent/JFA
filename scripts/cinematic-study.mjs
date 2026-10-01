import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,readJson,exists,runLogged,sourceFingerprint,validateAutomation} from './lib/harness.mjs';
import {ue} from './ue.mjs';
const mode=process.argv[2],c=await config(),stateFile=path.join(root,'.harness/cinematic-study-state.json');
let state=await exists(stateFile)?await readJson(stateFile):{};
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
const editor=path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),project=path.join(root,c.uproject);
if(mode==='build'||mode==='tests'){
 const before=await sourceFingerprint();const r=await ue(mode==='build'?'build':'test',mode==='build'?[process.argv[3]??'--suffix=73107']:[]);
 if(before!==await sourceFingerprint())throw Error('Product changed during '+mode);
 state[mode]={...r,sourceFingerprint:before};
}else if(mode==='assets'||mode==='reopen'){
 const r=await runLogged('cinematic-study-'+mode,editor,[project,'-ExecutePythonScript='+path.join(root,mode==='assets'?'scripts/create_cinematic_study.py':'scripts/check_cinematic_study.py'),...common]);
 const log=await fs.readFile(r.logPath,'utf8');
 if(!log.includes(mode==='assets'?'CINEMATIC_STUDY_ASSETS_PASS':'CINEMATIC_STUDY_REOPEN_PASS')||/LogPython: Error|Fatal error|Failed to compile Material/.test(log))throw Error('Study editor operation failed '+r.logPath);
 state[mode]={...r,sourceFingerprint:await sourceFingerprint()};
}else if(mode==='audit'){
 const output=path.join(root,'Saved/CinematicStudy');await fs.mkdir(output,{recursive:true});
 const r=await runLogged('cinematic-study-audit',editor,[project,'/LivingVines/Examples/CinematicStudy/LV_CinematicStudy','-game','-LivingVinesAudit','-LivingVinesCinematicStudy','-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080',...common],{timeoutMs:300000});
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('CINEMATIC_STUDY_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/LIVING_VINES_ASSERT .*FAIL|Fatal error|LogPCG: Error/.test(log))throw Error('Study runtime failed '+r.logPath);
 const ffmpeg=path.join(root,'.harness/video-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe');
 await runLogged('cinematic-study-video',ffmpeg,['-y','-framerate','6','-i',path.join(output,'frames/growth-%04d.png'),'-c:v','libx264','-pix_fmt','yuv420p','-crf','19',path.join(output,'growth.mp4')]);
 const saved=path.join(r.directory,'artifacts');await fs.cp(output,saved,{recursive:true});state.audit={...r,saved,sourceFingerprint:await sourceFingerprint()};
}else if(mode==='adopt'){
 const key=process.argv[3],dir=path.resolve(process.argv[4]);if(!['build','tests'].includes(key))throw Error('Adopt build/tests only');
 const r=await readJson(path.join(dir,'result.json'));if(r.exitCode!==0||r.timedOut)throw Error('Cannot adopt failed run');
 state[key]={directory:dir,logPath:r.logPath,sourceFingerprint:await sourceFingerprint()};
 if(key==='tests'){const arg=r.args.find(x=>x.startsWith('-ReportExportPath='));if(!arg)throw Error('No test report');state.tests.report=arg.slice(18);}
}else if(mode==='verify'){
 const fp=await sourceFingerprint();for(const key of ['build','tests','assets','reopen','audit']){if(!state[key])throw Error('Missing study '+key);const r=await readJson(path.join(state[key].directory,'result.json'));if(r.exitCode!==0||r.timedOut)throw Error('Failed '+key);if(key!=='assets'&&state[key].sourceFingerprint!==fp)throw Error('Stale '+key);}
 const report=await readJson(path.join(state.tests.report,'index.json'));const n=validateAutomation(report,[...c.requiredTestGroups,'JFA.Cinematic']);if(n<19)throw Error('Original or cinematic tests missing');
 for(const f of ['fixtures.json','audit.txt','frame-gpu.csv','performance.csv','geometry.csv','continuous-gallery.png','legacy-gallery.png','cleared.png','replant.png','growth.mp4'])if(!await exists(path.join(state.audit.saved,f)))throw Error('Missing study '+f);
 const rows=(await fs.readFile(path.join(state.audit.saved,'performance.csv'),'utf8')).trim().split(/\r?\n/).slice(1);if(rows.length<1000||rows.some(x=>!(+x.split(',')[1]>0)))throw Error('Incomplete actual GPU sampling');
 console.log('PASS fixed neutral fixtures + bounded continuous/GPU spatial prototypes; not cinematic art approval');
}else throw Error('Use assets|reopen|audit|adopt|verify');
if(mode!=='verify')await fs.writeFile(stateFile,JSON.stringify(state,null,2)+'\n');
