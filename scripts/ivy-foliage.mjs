import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,readJson,exists,runLogged,sourceFingerprint,validateAutomation} from './lib/harness.mjs';
import {ue} from './ue.mjs';
import {ivyVisualDecision,ivyVisualArtifacts} from './lib/ivy-visual-gate.mjs';
const mode=process.argv[2],c=await config(),file=path.join(root,'.harness/ivy-foliage-state.json');
let state=await exists(file)?await readJson(file):{};
const before=await sourceFingerprint();
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
const editor=path.join(c.engineRoot,'Engine/Binaries/Win64/UnrealEditor.exe'),project=path.join(root,c.uproject);
const images=['CornerFront1','CornerSide1','WindowFront1','WindowSide1','CylinderFront1','CylinderSide1','ArchFront1','ArchSide1','leaf-young','leaf-unfolding','leaf-mature','root-macro','petiole-macro','fork-macro','fork-leafy-macro','dense-gallery','sparse-gallery','cleared','replant','backlit','tip-macro','ledge-front','ledge-side'].map(s=>s+'.png');
async function audit(label,exe,args,savedRoot){
 const dir=path.join(savedRoot,'IvyFoliage');await fs.mkdir(dir,{recursive:true});
 const frames=path.join(dir,'frames');if(await exists(frames))for(const f of await fs.readdir(frames))if(/^unfold-[0-9]+\.png$/.test(f))await fs.rm(path.join(frames,f));
 for(const f of [...images,...['mature','mature-wide'].flatMap(x=>['dynamic','static','background'].map(y=>x+'-'+y+'.png')),'bake.json','comparison.json','core-gpu.csv','audit.txt','geometry.csv','performance.csv','unfold.mp4','saved-static-macro.png'])await fs.rm(path.join(dir,f),{force:true});
 const r=await runLogged(label,exe,[...args,'-LivingVinesAudit','-IvyFoliageAudit','-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080',...common],{timeoutMs:360000});
 if(!args.includes('-IvyFoliageCreateBake')&&!await exists(path.join(dir,'saved-static-macro.png')))throw Error('Missing cold static snapshot render');
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('IVY_FOLIAGE_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Ivy real GPU audit failed '+r.logPath);
 for(let i=0;i<=40;i++)if(!await exists(path.join(frames,'unfold-'+String(i).padStart(4,'0')+'.png')))throw Error('Missing actual unfold frame '+i);
 for(const f of images)if(!await exists(path.join(dir,f)))throw Error('Missing actual ivy image '+f);
 await runLogged('ivy-unfold-video',path.join(root,'.harness/video-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe'),['-y','-framerate','10','-i',path.join(dir,'frames/unfold-%04d.png'),'-c:v','libx264','-pix_fmt','yuv420p','-crf','18',path.join(dir,'unfold.mp4')]);
 const saved=path.join(r.directory,'artifacts');await fs.cp(dir,saved,{recursive:true});return {...r,saved,checks:[...log.matchAll(/LIVING_VINES_ASSERT .* PASS/g)].length};
}
if(mode==='build'||mode==='tests')state[mode]=await ue(mode==='build'?'build':'test',mode==='build'?[process.argv[3]??'--suffix=73120']:[]);
else if(['asset-review','assets','reopen'].includes(mode)){
 const script=mode==='asset-review'?'review_ivy_textures.py':mode==='assets'?'create_ivy_foliage.py':'check_ivy_foliage.py';
 const marker=mode==='asset-review'?'IVY_TEXTURE_REVIEW_PASS':mode==='assets'?'IVY_FOLIAGE_ASSETS_PASS':'IVY_FOLIAGE_REOPEN_PASS';
 const r=await runLogged('ivy-foliage-'+mode,editor,[project,'-ExecutePythonScript='+path.join(root,'scripts',script),...common]);
 const log=await fs.readFile(r.logPath,'utf8');if(!log.includes(marker)||/LogPython: Error|Fatal error|Failed to compile Material/.test(log))throw Error('Ivy editor operation failed '+r.logPath);state[mode]=r;
}else if(mode==='bake'){
 const output='/LivingVines/Art/IvySnapshots/Run'+Date.now()+'/SM_Mature';
 state.bake=await audit('ivy-foliage-bake',editor,[project,'/LivingVines/Examples/CinematicStudy/LV_IvyFoliage','-game','-IvyFoliageCreateBake','-IvyBakeOutput='+output,'-ExecCmds=r.AntiAliasingMethod 1,r.Lumen.DiffuseIndirect.Allow 0,r.Lumen.Reflections.Allow 0,r.Shadow.Virtual.Cache 0,r.EyeAdaptationQuality 0,r.Streaming.FullyLoadUsedTextures 1,r.VolumetricFog.TemporalReprojection 0'],path.join(root,'Saved'));
 for(const f of ['mature-dynamic.png','mature-static.png','mature-background.png','bake.json'])if(!await exists(path.join(state.bake.saved,f)))throw Error('Missing new ivy bake evidence '+f);
 state.bake.snapshot=await readJson(path.join(state.bake.saved,'bake.json'));
 await runLogged('ivy-bake-comparison',c.python??'C:/Users/hc1449/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe',['scripts/compare_bake.py',state.bake.saved,'mature','mature-wide']);
 state.bake.comparison=await readJson(path.join(state.bake.saved,'comparison.json'));
}else if(mode==='bake-reopen'){
 if(!state.bake?.snapshot?.asset)throw Error('Capture a real ivy snapshot first');
 state[mode]=await audit('ivy-foliage-bake-reopen',editor,[project,'/LivingVines/Examples/CinematicStudy/LV_IvyFoliage','-game','-IvyFoliageCreateBake','-IvyBakeExisting='+state.bake.snapshot.asset],path.join(root,'Saved'));
 await runLogged('ivy-bake-reopen-comparison','C:/Users/hc1449/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe',['scripts/compare_bake.py',state[mode].saved,'mature','mature-wide']);
 state[mode].comparison=await readJson(path.join(state[mode].saved,'comparison.json'));
}else if(mode==='relocate-snapshot'){
 const r=await runLogged('ivy-foliage-relocate-snapshot',editor,[project,'-ExecutePythonScript='+path.join(root,'scripts/relocate_ivy_snapshot.py'),...common]);if(!(await fs.readFile(r.logPath,'utf8')).includes('IVY_SNAPSHOT_RELOCATE_PASS'))throw Error('Snapshot relocation failed');state[mode]=r;const rename=await readJson(path.join(root,'Saved/IvyFoliage/renamed-snapshot.json'));state.bake.snapshot.originalAsset=state.bake.snapshot.asset;state.bake.snapshot.asset=rename.destination;
}else if(mode==='link-snapshot'){
 if(!state.bake?.snapshot?.asset)throw Error('Capture a real ivy snapshot first');
 const r=await runLogged('ivy-foliage-link-snapshot',editor,[project,'-ExecutePythonScript='+path.join(root,'scripts/link_ivy_snapshot.py'),...common]);if(!(await fs.readFile(r.logPath,'utf8')).includes('IVY_SNAPSHOT_LINK_PASS'))throw Error('Snapshot link failed');state[mode]=r;
}else if(mode==='audit'){
 state.audit=await audit('ivy-foliage-audit',editor,[project,'/LivingVines/Examples/CinematicStudy/LV_IvyFoliage','-game'],path.join(root,'Saved'));
 }else if(mode==='host'||mode==='package'){
 const tasks=mode==='host'?['build-plugin','prepare-host','host-build']:['package-host'];
 for(const task of tasks)await runLogged('ivy-'+task,process.execPath,['scripts/plugin.mjs',task],{timeoutMs:2400000});
 const p=await readJson(path.join(root,'.harness/plugin-state.json'));
 state[mode]=await audit('ivy-foliage-'+mode,mode==='host'?editor:path.join(p.gamePackage,'Windows/LivingVinesHost.exe'),mode==='host'?[path.join(p.host,'LivingVinesHost.uproject'),'/LivingVines/Examples/CinematicStudy/LV_IvyFoliage','-game']:['/LivingVines/Examples/CinematicStudy/LV_IvyFoliage'],mode==='host'?path.join(p.host,'Saved'):path.join(p.gamePackage,'Windows/LivingVinesHost/Saved'));
 state[mode].installation=mode==='host'?{buildPlugin:p.buildPlugin,hostBuild:p.hostBuild,host:p.host}:p.packageHost;
 }else if(mode==='regression'){
 const r=await runLogged('ivy-legacy-regression',process.execPath,['scripts/natural-skeleton.mjs','regression']);const old=await readJson(path.join(root,'.harness/natural-skeleton-state.json'));state.regression={...r,oldMaps:old.regression.oldMaps,timeline:old.regression.timeline};
}else if(mode==='verify'){
 for(const k of ['build','tests','assets','reopen','audit','bake-reopen','regression','host','package']){if(!state[k])throw Error('Missing ivy '+k);const r=await readJson(path.join(state[k].directory,'result.json'));if(r.exitCode!==0||r.timedOut||k!=='assets'&&state[k].sourceFingerprint!==before)throw Error('Failed/stale ivy '+k);}
 if(validateAutomation(await readJson(path.join(state.tests.report,'index.json')),c.requiredTestGroups)<22||state.audit.checks<72)throw Error('Missing ivy GPU/behaviour coverage');
 const m1=await readJson(path.join(root,'.harness/natural-skeleton-state.json'));if(m1.audit?.sourceFingerprint!==before||m1.audit.checks<22)throw Error('Missing current M1 runtime regression');
 if(state.regression.oldMaps.length!==4||state.regression.timeline.checks<62||state.regression.timeline.sourceFingerprint!==before)throw Error('Missing legacy map/record regression');
 for(const r of state.regression.oldMaps){const proof=await readJson(path.join(r.directory,'result.json'));if(proof.exitCode!==0||proof.timedOut||proof.spawnError)throw Error('Failed legacy map '+r.directory);}
 for(const r of [state.host.installation.buildPlugin,state.host.installation.hostBuild,state.package.installation]){const proof=await readJson(path.join(r.directory,'result.json'));if(r.sourceFingerprint!==before||proof.exitCode!==0||proof.timedOut||proof.spawnError)throw Error('Failed/stale isolated installation');}
 for(const k of ['audit','host','package'])if(state[k].checks<72)throw Error('Incomplete current ivy runtime '+k);
 const comparison=state['bake-reopen'].comparison;if(!comparison?.passed||comparison.rows.length!==2||comparison.thresholds.minimumIoU!==.96||comparison.thresholds.maximumForegroundColorMAE255!==4)throw Error('Current static material/geometry parity failed');
 const accepted=await readJson(path.join(root,'docs/evidence/ivy-foliage/acceptance.json'));if(!accepted.passed||accepted.sourceFingerprint!==before)throw Error('Ivy visual/independent acceptance incomplete');
 const visualDir=path.join(root,'docs/evidence/ivy-foliage');
 const visual=ivyVisualDecision(await readJson(path.join(visualDir,'visual-decision.json')),before,await ivyVisualArtifacts(visualDir));
 if(!visual.passed)throw Error('Ivy image review invalid: '+visual.reason);
 for(const f of [...images,'saved-static-macro.png','unfold.mp4','visual-review.md','performance.csv'])if(!await exists(path.join(root,'docs/evidence/ivy-foliage',f)))throw Error('Missing archived ivy '+f);
 console.log('PASS ivy foliage, birth-age unfolding, independent host and cooked runtime');
}else throw Error('build|tests|asset-review|assets|reopen|audit|regression|verify');
if(mode!=='verify'){const after=await sourceFingerprint();if(!['assets','asset-review','bake','link-snapshot','relocate-snapshot'].includes(mode)&&after!==before)throw Error('Product changed during ivy '+mode);state[mode].sourceFingerprint=after;await fs.writeFile(file,JSON.stringify(state,null,2)+'\n');}
