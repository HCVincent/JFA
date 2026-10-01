import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,readJson,exists,runLogged,sourceFingerprint} from './lib/harness.mjs';
import {ue} from './ue.mjs';
const c=await config(),mode=process.argv[2],file=path.join(root,'.harness/ivy-canopy-state.json');
const state=await exists(file)?await readJson(file):{},before=await sourceFingerprint();
const editor=path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),project=path.join(root,c.uproject);
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
if(mode==='build')state.build=await ue('build',[process.argv[3]??'--suffix=73201']);
else if(mode==='tests')state.tests=await ue('test');
else if(mode==='assets'){
 state.assets=await runLogged('ivy-canopy-assets',editor,[project,'-ExecutePythonScript='+path.join(root,'scripts/create_ivy_canopy.py'),...common],{timeoutMs:360000});
 const log=await fs.readFile(state.assets.logPath,'utf8');if(!log.includes('IVY_CANOPY_ASSETS_PASS')||/LogPython: Error|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Canopy asset generation failed');
}else if(['preview','audit','bake','bake-reopen'].includes(mode)){
 const baking=mode.startsWith('bake'),extra=[];
 if(baking){extra.push('-IvyCanopyBake');
  if(mode==='bake')extra.push('-CanopyBakeOutput=/LivingVines/Art/CanopySnapshots/Run'+Date.now()+'/SM_Canopy');
  else {if(!state.bake?.snapshot?.asset)throw Error('Capture canopy bake first');extra.push('-CanopyBakeExisting='+state.bake.snapshot.asset);}
 }
 const dir=path.join(root,'Saved/IvyFoliage');await fs.mkdir(dir,{recursive:true});
 const names=['canopy-young','canopy-front-317','canopy-side-317','canopy-bare-317','canopy-front-911','canopy-front-2027','canopy-cluster','canopy-hero'];
 if(mode==='audit')names.push('canopy-spatial-cleared','canopy-recovered','canopy-replanted');
 if(baking)names.push('canopy-bake-dynamic','canopy-bake-static','canopy-bake-background');
 for(const name of names)await fs.rm(path.join(dir,name+'.png'),{force:true});
 const r=await runLogged('ivy-canopy-'+mode,editor,[project,'/LivingVines/Examples/CinematicStudy/LV_IvyCanopy','-game','-LivingVinesAudit','-IvyFoliageAudit','-IvyCanopyPreview',...(mode==='audit'?['-IvyCanopyAudit']:[]),...extra,'-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080',...common],{timeoutMs:360000});
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('IVY_CANOPY_PREVIEW_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Canopy preview failed '+r.logPath);
 r.saved=path.join(r.directory,'artifacts');await fs.mkdir(r.saved,{recursive:true});
 for(const name of [...names.map(x=>x+'.png'),'canopy-preview.txt','canopy-geometry.csv'])await fs.copyFile(path.join(dir,name),path.join(r.saved,name));state[mode]=r;
 if(baking){state[mode].snapshot=await readJson(path.join(dir,'canopy-bake.json'));await fs.copyFile(path.join(dir,'canopy-bake.json'),path.join(r.saved,'canopy-bake.json'));
  await runLogged('canopy-bake-parity',c.python??'C:/Users/hc1449/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe',['scripts/compare_bake.py',r.saved,'canopy-bake']);state[mode].comparison=await readJson(path.join(r.saved,'comparison.json'));}
}else throw Error('build|assets|preview');
const after=await sourceFingerprint();if(!['assets','bake'].includes(mode)&&after!==before)throw Error('Product changed during canopy '+mode);
state[mode].sourceFingerprint=after;await fs.writeFile(file,JSON.stringify(state,null,2)+'\n');
