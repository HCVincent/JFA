import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,runLogged,sourceFingerprint,readJson} from './lib/harness.mjs';
const c=await config(),mode=process.argv[2],before=await sourceFingerprint();
if(!['assets','capture','whole-assets','whole','whole-audit','bake','bake-reopen'].includes(mode))throw Error('leaf-study.mjs assets|capture|whole-assets|whole|whole-audit|bake|bake-reopen');
const assets=mode.endsWith('assets'),whole=!assets&&mode!=='capture',bake=mode.startsWith('bake');
const extra=[];
if(bake){extra.push('-IvyCanopyBake');if(mode==='bake')extra.push('-CanopyBakeOutput=/LivingVines/Art/LeafStudySnapshots/Run'+Date.now()+'/SM_Organized');
 else extra.push('-CanopyBakeExisting='+(await readJson(path.join(root,'.harness/leaf-study-bake.json'))).snapshot.asset);}
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
const args=assets?['-ExecutePythonScript='+path.join(root,mode==='assets'?'scripts/create_leaf_study.py':'scripts/create_organized_canopy.py')]:[
 '/LivingVines/Examples/CinematicStudy/'+(whole?'LV_OrganizedCanopy':'LV_LeafStudy'),'-game','-LivingVinesAudit','-IvyFoliageAudit',whole?'-IvyCanopyPreview':'-IvyLeafStudy',...(mode==='whole-audit'?['-IvyCanopyAudit']:[]),...extra,
 '-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080'];
const r=await runLogged('leaf-study-'+mode,path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),[path.join(root,c.uproject),...args,...common],{timeoutMs:360000});
const log=await fs.readFile(r.logPath,'utf8');
const marker=mode==='whole-assets'?'ORGANIZED_CANOPY_ASSETS_PASS':assets?'IVY_LEAF_STUDY_ASSETS_PASS':whole?'IVY_CANOPY_PREVIEW_COMPLETE PASS':'IVY_LEAF_STUDY_COMPLETE PASS';
if(!log.includes(marker)||!log.includes('LogD3D12RHI')||/LogPython: Error|LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Leaf study failed: '+r.logPath);
if(!assets){
 // Capture creates a new static mesh asset; all read-only runs require an unchanged product.
 if(mode!=='bake'&&await sourceFingerprint()!==before)throw Error('Source changed during leaf study');
 r.artifacts=path.join(r.directory,'artifacts');await fs.mkdir(r.artifacts,{recursive:true});
 const names=whole?['young','front-317','side-317','bare-317','front-911','front-2027','cluster','hero'].map(x=>'canopy-'+x+'.png').concat(['canopy-preview.txt','canopy-geometry.csv','canopy-performance.csv','canopy-core-gpu.csv']):['StudyFrontBaseline','StudyFrontOrganized','StudySideOrganized','StudyFrontVariation','face','backlit','reverse'].map(x=>'leaf-'+x+'.png').concat(['leaf-study.txt','leaf-study.csv']);
 if(mode==='whole-audit')names.push(...['spatial-cleared','recovered','replanted'].map(x=>'canopy-'+x+'.png'));
 if(bake)names.push(...['canopy-bake','canopy-wide'].flatMap(x=>['dynamic','static','background'].map(y=>x+'-'+y+'.png')),'canopy-bake.json');
 for(const name of names)await fs.copyFile(path.join(root,'Saved/IvyFoliage',name),path.join(r.artifacts,name));
 if(bake){r.snapshot=await readJson(path.join(r.artifacts,'canopy-bake.json'));await runLogged('organized-bake-parity',c.python??'C:/Users/hc1449/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe',['scripts/compare_bake.py',r.artifacts,'canopy-bake','canopy-wide']);r.comparison=await readJson(path.join(r.artifacts,'comparison.json'));}
}
r.sourceFingerprint=await sourceFingerprint();
await fs.writeFile(path.join(root,'.harness/leaf-study-'+mode+'.json'),JSON.stringify(r,null,2)+'\n');
console.log(JSON.stringify(r,null,2));
