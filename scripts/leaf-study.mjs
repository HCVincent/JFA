import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,runLogged,sourceFingerprint,readJson} from './lib/harness.mjs';
const c=await config(),mode=process.argv[2],before=await sourceFingerprint(),started=Date.now();
const contact=process.argv.includes('--contact'),exploring=contact||process.argv.includes('--exploring'),climbing=exploring||process.argv.includes('--climbing'),prefix=contact?'contact-study':exploring?'exploring-study':climbing?'climbing-study':'leaf-study';
if(exploring&&!['whole','whole-audit','bake','bake-reopen','video'].includes(mode))throw Error('Exploring study supports whole|whole-audit|bake|bake-reopen|video; create the separate fixture first.');
if(!['assets','capture','whole-assets','whole','whole-audit','bake','bake-reopen','video','supports-assets','supports'].includes(mode))throw Error('leaf-study.mjs assets|capture|whole-assets|whole|whole-audit|bake|bake-reopen|video|supports-assets|supports [--climbing]');
if(mode.startsWith('supports')&&!climbing)throw Error('Support study currently requires --climbing');
const assets=mode.endsWith('assets'),whole=!assets&&mode!=='capture',bake=mode.startsWith('bake');
const extra=[];
if(mode==='video')extra.push('-IvyCanopyVideo');
if(bake){extra.push('-IvyCanopyBake');if(mode==='bake')extra.push('-CanopyBakeOutput=/LivingVines/Art/LeafStudySnapshots/Run'+Date.now()+'/SM_Organized');
 else extra.push('-CanopyBakeExisting='+(await readJson(path.join(root,'.harness/'+prefix+'-bake.json'))).snapshot.asset);}
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
if(climbing)common.push('-IvyClimbingStudy');
const args=assets?['-ExecutePythonScript='+path.join(root,mode==='supports-assets'?'scripts/create_climbing_supports.py':mode==='assets'?(climbing?'scripts/create_climbing_leaf_study.py':'scripts/create_leaf_study.py'):'scripts/create_organized_canopy.py')]:[
 exploring?'/Game/Diagnostics/CrazyIvy/'+(contact?'LV_ContactNeutral':'LV_ExploringNeutral'):'/LivingVines/Examples/CinematicStudy/'+(mode==='supports'?'LV_ClimbingSupports':whole?(climbing?'LV_ClimbingCanopy':'LV_OrganizedCanopy'):(climbing?'LV_ClimbingLeafStudy':'LV_LeafStudy')),'-game','-LivingVinesAudit','-IvyFoliageAudit',mode==='supports'?'-IvyCanopySupports':whole?'-IvyCanopyPreview':'-IvyLeafStudy',...(mode==='whole-audit'?['-IvyCanopyAudit']:[]),...extra,
 '-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080'];
const r=await runLogged(prefix+'-'+mode,path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),[path.join(root,c.uproject),...args,...common],{timeoutMs:360000});
const log=await fs.readFile(r.logPath,'utf8');
const marker=mode==='supports-assets'?'CLIMBING_SUPPORTS_ASSETS_PASS':mode==='supports'?'IVY_CANOPY_SUPPORTS_COMPLETE PASS':mode==='video'?'IVY_CANOPY_VIDEO_COMPLETE PASS':mode==='whole-assets'?'ORGANIZED_CANOPY_ASSETS_PASS':assets?'IVY_LEAF_STUDY_ASSETS_PASS':whole?'IVY_CANOPY_PREVIEW_COMPLETE PASS':'IVY_LEAF_STUDY_COMPLETE PASS';
if(!log.includes(marker)||!log.includes('LogD3D12RHI')||/LogPython: Error|LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Leaf study failed: '+r.logPath);
if(!assets){
 // Capture creates a new static mesh asset; all read-only runs require an unchanged product.
 if(mode!=='bake'&&await sourceFingerprint()!==before)throw Error('Source changed during leaf study');
 r.artifacts=path.join(r.directory,'artifacts');await fs.mkdir(r.artifacts,{recursive:true});
 const names=mode==='supports'?['CornerFront1','CornerSide1','WindowFront1','WindowSide1','CylinderFront1','CylinderSide1','ArchFront1','ArchSide1','Gallery1','Gallery0','ArchFront0','ArchSide0','root-macro','petiole-macro','fork-macro','support-cleared','support-replanted','tip-macro','backlit'].map(x=>'canopy-'+x+'.png').concat(['canopy-supports.txt','canopy-supports-geometry.csv','canopy-performance.csv','canopy-core-gpu.csv']):mode==='video'?['canopy-video.txt','canopy-performance.csv','canopy-core-gpu.csv']:whole?['young','front-317','side-317','bare-317','front-911','front-2027','cluster','hero'].map(x=>'canopy-'+x+'.png').concat(['canopy-preview.txt','canopy-geometry.csv','canopy-performance.csv','canopy-core-gpu.csv']):['StudyFrontBaseline','StudyFrontOrganized','StudySideOrganized','StudyFrontVariation','face','backlit','reverse'].map(x=>'leaf-'+x+'.png').concat(['leaf-study.txt','leaf-study.csv']);
 if(mode==='whole-audit')names.push(...['spatial-cleared','recovered','replanted'].map(x=>'canopy-'+x+'.png'));
 if(bake)names.push(...['canopy-bake','canopy-wide'].flatMap(x=>['dynamic','static','background'].map(y=>x+'-'+y+'.png')),'canopy-bake.json');
 for(const name of names)await fs.copyFile(path.join(root,'Saved/IvyFoliage',name),path.join(r.artifacts,name));
 if(mode==='video')for(const [clip,count] of [['unfold',41],['growth',121]]){
  const frames=path.join(root,'Saved/IvyFoliage/canopy-frames');
  for(let i=0;i<count;i++){const f=path.join(frames,clip+'-'+String(i).padStart(4,'0')+'.png');if((await fs.stat(f)).mtimeMs<started)throw Error('Stale video frame '+f);}
  await runLogged(prefix+'-'+clip+'-encode',path.join(root,'.harness/video-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe'),['-y','-framerate','10','-i',path.join(frames,clip+'-%04d.png'),'-frames:v',String(count),'-c:v','libx264','-pix_fmt','yuv420p','-crf','18',path.join(r.artifacts,clip+'.mp4')]);
 }
 if(bake){r.snapshot=await readJson(path.join(r.artifacts,'canopy-bake.json'));await runLogged('organized-bake-parity',c.python??'C:/Users/hc1449/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe',['scripts/compare_bake.py',r.artifacts,'canopy-bake','canopy-wide']);r.comparison=await readJson(path.join(r.artifacts,'comparison.json'));}
}
r.sourceFingerprint=await sourceFingerprint();
await fs.writeFile(path.join(root,'.harness/'+prefix+'-'+mode+'.json'),JSON.stringify(r,null,2)+'\n');
console.log(JSON.stringify(r,null,2));
