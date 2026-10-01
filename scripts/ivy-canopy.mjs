import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,readJson,exists,runLogged,sourceFingerprint} from './lib/harness.mjs';
import {ue} from './ue.mjs';
const c=await config(),mode=process.argv[2],file=path.join(root,'.harness/ivy-canopy-state.json');
const state=await exists(file)?await readJson(file):{},before=await sourceFingerprint();
const editor=path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),project=path.join(root,c.uproject);
const target=process.argv.includes('--host')?'host':process.argv.includes('--package')?'package':null;
if(target&&!['audit','supports','video'].includes(mode))throw Error('Installation target supports audit, supports and video only');
const installation=target?await readJson(path.join(root,'.harness/plugin-state.json')):null;
const exe=target==='package'?path.join(installation.gamePackage,'Windows/LivingVinesHost.exe'):editor;
const lead=target==='package'?[]:[target==='host'?path.join(installation.host,'LivingVinesHost.uproject'):project];
const savedRoot=target==='package'?path.join(installation.gamePackage,'Windows/LivingVinesHost/Saved'):target==='host'?path.join(installation.host,'Saved'):path.join(root,'Saved');
const key=target?target+'-'+mode:mode;
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
if(mode==='build')state.build=await ue('build',[process.argv[3]??'--suffix=73201']);
else if(mode==='tests')state.tests=await ue('test');
else if(mode==='host'||mode==='package'){
 for(const task of mode==='host'?['build-plugin','prepare-host','host-build']:['package-host'])state[mode]=await runLogged('canopy-'+task,process.execPath,['scripts/plugin.mjs',task],{timeoutMs:2400000});
 state[mode].installation=await readJson(path.join(root,'.harness/plugin-state.json'));
}else if(mode==='video'){
 const dir=path.join(savedRoot,'IvyFoliage'),frames=path.join(dir,'canopy-frames');await fs.mkdir(frames,{recursive:true});
 for(const f of await fs.readdir(frames))if(/^(unfold|growth)-[0-9]+\.png$/.test(f))await fs.rm(path.join(frames,f));
 const r=await runLogged('ivy-canopy-'+key,exe,[...lead,'/LivingVines/Examples/CinematicStudy/LV_IvyCanopy',...(target==='package'?[]:['-game']),'-LivingVinesAudit','-IvyFoliageAudit','-IvyCanopyPreview','-IvyCanopyVideo','-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080',...common],{timeoutMs:360000});
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('IVY_CANOPY_VIDEO_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Canopy video failed '+r.logPath);
 r.saved=path.join(r.directory,'artifacts');await fs.mkdir(r.saved,{recursive:true});
 for(const [clip,count] of [['unfold',41],['growth',121]]){
  for(let i=0;i<count;i++)if(!await exists(path.join(frames,clip+'-'+String(i).padStart(4,'0')+'.png')))throw Error('Missing real canopy frame '+clip+i);
  await runLogged('canopy-'+clip+'-video',path.join(root,'.harness/video-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe'),['-y','-framerate','10','-i',path.join(frames,clip+'-%04d.png'),'-c:v','libx264','-pix_fmt','yuv420p','-crf','18',path.join(r.saved,clip+'.mp4')]);
 }
 await fs.cp(frames,path.join(r.saved,'frames'),{recursive:true});await fs.copyFile(path.join(dir,'canopy-video.txt'),path.join(r.saved,'canopy-video.txt'));state[key]=r;
}
else if(['assets','supports-assets'].includes(mode)){
 const supports=mode==='supports-assets';
 state[mode]=await runLogged('ivy-canopy-'+mode,editor,[project,'-ExecutePythonScript='+path.join(root,supports?'scripts/create_canopy_supports.py':'scripts/create_ivy_canopy.py'),...common],{timeoutMs:360000});
 const log=await fs.readFile(state[mode].logPath,'utf8');if(!log.includes(supports?'CANOPY_SUPPORTS_ASSETS_PASS':'IVY_CANOPY_ASSETS_PASS')||/LogPython: Error|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Canopy asset generation failed');
}else if(mode==='supports'){
 const names=['CornerFront1','CornerSide1','WindowFront1','WindowSide1','CylinderFront1','CylinderSide1','ArchFront1','ArchSide1','Gallery1','Gallery0','ArchFront0','ArchSide0','root-macro','petiole-macro','fork-macro','support-cleared','support-replanted','tip-macro','backlit'].map(x=>'canopy-'+x+'.png');
 const dir=path.join(savedRoot,'IvyFoliage');await fs.mkdir(dir,{recursive:true});
 for(const name of names)await fs.rm(path.join(dir,name),{force:true});
 const r=await runLogged('ivy-canopy-'+key,exe,[...lead,'/LivingVines/Examples/CinematicStudy/LV_CanopySupports',...(target==='package'?[]:['-game']),'-LivingVinesAudit','-IvyFoliageAudit','-IvyCanopySupports','-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080',...common],{timeoutMs:360000});
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('IVY_CANOPY_SUPPORTS_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Canopy supports failed '+r.logPath);
 r.saved=path.join(r.directory,'artifacts');await fs.mkdir(r.saved,{recursive:true});
 for(const name of [...names,'canopy-supports.txt','canopy-supports-geometry.csv','canopy-performance.csv','canopy-core-gpu.csv'])await fs.copyFile(path.join(dir,name),path.join(r.saved,name));state[key]=r;
}else if(['preview','audit','bake','bake-reopen'].includes(mode)){
 const baking=mode.startsWith('bake'),extra=[];
 if(baking){extra.push('-IvyCanopyBake');
  if(mode==='bake')extra.push('-CanopyBakeOutput=/LivingVines/Art/CanopySnapshots/Run'+Date.now()+'/SM_Canopy');
  else {if(!state.bake?.snapshot?.asset)throw Error('Capture canopy bake first');extra.push('-CanopyBakeExisting='+state.bake.snapshot.asset);}
 }
 const dir=path.join(savedRoot,'IvyFoliage');await fs.mkdir(dir,{recursive:true});
 const names=['canopy-young','canopy-front-317','canopy-side-317','canopy-bare-317','canopy-front-911','canopy-front-2027','canopy-cluster','canopy-hero'];
 if(mode==='audit')names.push('canopy-spatial-cleared','canopy-recovered','canopy-replanted');
 if(baking)names.push(...['canopy-bake','canopy-wide'].flatMap(x=>['dynamic','static','background'].map(y=>x+'-'+y)));
 for(const name of names)await fs.rm(path.join(dir,name+'.png'),{force:true});
 const r=await runLogged('ivy-canopy-'+key,exe,[...lead,'/LivingVines/Examples/CinematicStudy/LV_IvyCanopy',...(target==='package'?[]:['-game']),'-LivingVinesAudit','-IvyFoliageAudit','-IvyCanopyPreview',...(mode==='audit'?['-IvyCanopyAudit']:[]),...extra,'-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080',...common],{timeoutMs:360000});
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('IVY_CANOPY_PREVIEW_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Canopy preview failed '+r.logPath);
 r.saved=path.join(r.directory,'artifacts');await fs.mkdir(r.saved,{recursive:true});
 for(const name of [...names.map(x=>x+'.png'),'canopy-preview.txt','canopy-geometry.csv','canopy-performance.csv','canopy-core-gpu.csv'])await fs.copyFile(path.join(dir,name),path.join(r.saved,name));state[key]=r;
 if(baking){state[mode].snapshot=await readJson(path.join(dir,'canopy-bake.json'));await fs.copyFile(path.join(dir,'canopy-bake.json'),path.join(r.saved,'canopy-bake.json'));
  await runLogged('canopy-bake-parity',c.python??'C:/Users/hc1449/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe',['scripts/compare_bake.py',r.saved,'canopy-bake','canopy-wide']);state[mode].comparison=await readJson(path.join(r.saved,'comparison.json'));}
}else throw Error('build|tests|assets|supports-assets|preview|audit|supports|bake|bake-reopen');
const after=await sourceFingerprint();if(!['assets','supports-assets','bake'].includes(mode)&&after!==before)throw Error('Product changed during canopy '+mode);
state[key].sourceFingerprint=after;if(target)state[key].installation=installation;await fs.writeFile(file+'.tmp',JSON.stringify(state,null,2)+'\n');await fs.rename(file+'.tmp',file);
