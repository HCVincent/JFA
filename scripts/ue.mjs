import fs from 'node:fs/promises';
import path from 'node:path';
import {spawn} from 'node:child_process';
import {root,config,exists,readJson,runLogged,validateAutomation} from './lib/harness.mjs';
export async function ue(command, args=[]) {
 const c=await config(), e=c.engineRoot;
 const version=await readJson(path.join(e,'Engine/Build/Build.version'));
 if(version.MajorVersion!==5||version.MinorVersion!==8) throw Error('Requires installed UE 5.8.x');
 const dotnet=path.join(e,'Engine/Binaries/ThirdParty/DotNet/10.0/win-x64/dotnet.exe');
 const ubt=path.join(e,'Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll');
 const editor=path.join(e,'Engine/Binaries/Win64/UnrealEditor.exe');
 const project=path.join(root,c.uproject);
 for(const p of [dotnet,ubt,editor]) if(!await exists(p)) throw Error('Missing UE tool '+p);
 if(command==='doctor') {
  console.log('UE '+[version.MajorVersion,version.MinorVersion,version.PatchVersion].join('.')+' CL '+version.Changelist);
  return runLogged('doctor',dotnet,[ubt,'-Mode=ValidatePlatforms','-Platforms=Win64'],{cwd:path.join(e,'Engine/Source')});
 }
 if(!await exists(project)) throw Error('Missing '+project+'; implement feat-001 first');
 if(command==='build' && c.msvcRoot) {
  const sdkRoot=path.join(root,'.harness/sdk');
  const link=path.join(sdkRoot,'HostWin64/Win64/VS2022',path.basename(c.msvcRoot));
  await fs.mkdir(path.dirname(link),{recursive:true});
  if(!await exists(link)) await fs.symlink(c.msvcRoot,link,'junction');
  process.env.UE_SDKS_ROOT=sdkRoot;
 }
 if(command==='build') {
  const suffix=args.find(a=>a.startsWith('--suffix='))?.slice(9);
  if(suffix&&!/^[1-9][0-9]{0,7}$/.test(suffix))throw Error('Invalid editor module suffix');
  // Explicit independent module names allow a new process to validate changes
  // while the user's existing editor keeps its already loaded DLLs.
  const hot=suffix?['-ModuleWithSuffix=JFA,'+suffix,'-ModuleWithSuffix=LivingVinesRuntime,'+suffix,'-ModuleWithSuffix=LivingVinesEditor,'+suffix]:['-NoHotReloadFromIDE'];
  return runLogged('build',dotnet,[ubt,c.editorTarget,'Win64','Development','-Project='+project,'-WaitMutex',...hot,args.includes('--serial')?'-MaxParallelActions=1':'-MaxParallelActions=4','-NoUBA',...(args.includes('--serial')?['-UBADisableWaitOnMem']:[])],{cwd:path.join(e,'Engine/Source'),env:{UBA_ROOT:path.join(root,'.harness/uba')}});
 }

 if(command==='surface-create'||command==='surface-reopen'||command==='surface-refresh') {
  const result=await runLogged(command,editor,[project,'-ExecutePythonScript='+path.join(root,command==='surface-create'?'scripts/create_surface.py':command==='surface-refresh'?'scripts/refresh_surface.py':'scripts/check_surface.py'),'-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes(command==='surface-create'?'SURFACE_SAVED':command==='surface-refresh'?'SURFACE_ROOTS_SAVED':'SURFACE_REOPEN_PASS')||/LogPython: Error|Failed to compile Material/.test(log))throw Error('Surface scene operation failed');
  return result;
 }
 if(command==='root-input') {
  for(const chart of (args.length?[Number(args[0])]:[1,2])) {
   if(![1,2].includes(chart))throw Error('Root audit chart must be 1 or 2');
   for(const stage of ['young','developing','mature','side'])await fs.rm(path.join(root,'Saved/JFA/root-'+chart+'-'+stage+'.png'),{force:true});
   const result=await runLogged('root-input-'+chart,editor,[project,'/Game/Maps/SurfaceGarden','-game','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput','-JFARootAudit='+chart]);
   const log=await fs.readFile(result.logPath,'utf8');
   if(!log.includes('LogD3D12RHI'))throw Error('Root audit requires real D3D12');
   if(!log.includes('MYCELIUM_ROOT_COMPLETE PASS')||/Fatal error|Failed to compile Material|MYCELIUM_INPUT_ASSERT .*FAIL|LogPCG: Error/.test(log))throw Error('Isolated root audit failed');
   for(const stage of ['young','developing','mature','side'])if(!await exists(path.join(root,'Saved/JFA/root-'+chart+'-'+stage+'.png')))throw Error('Missing root image');
  }
  return;
 }
 if(command==='surface-input') {
  await fs.rm(path.join(root,'Saved/JFA/surface-input.txt'),{force:true});
  const result=await runLogged(command,editor,[project,'/Game/Maps/SurfaceGarden','-game','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput','-JFASurfaceAudit']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes('MYCELIUM_SURFACE_COMPLETE PASS')||/Fatal error|Failed to compile Material|MYCELIUM_INPUT_ASSERT .*FAIL|LogPCG: Error/.test(log))throw Error('Surface input audit failed');
  if(!log.includes('LogD3D12RHI'))throw Error('Surface input requires actual D3D12');
  if(!await exists(path.join(root,'Saved/JFA/surface-input.txt')))throw Error('Missing surface input report');
  return result;
 }
 if(command==='surface-capture') {
  for(const scenario of (args.length?[Number(args[0])]:[1,2,3])) {
   if(![1,2,3].includes(scenario))throw Error('Invalid surface scenario');
   for(let i=0;i<3;i++)await fs.rm(path.join(root,'Saved/JFA/surface-scenario-'+scenario+'-'+i+'.png'),{force:true});
   const result=await runLogged(command+'-'+scenario,editor,[project,'/Game/Maps/SurfaceGarden','-game','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput','-JFACapture='+scenario,...(args[1]?['-JFACamera='+Number(args[1])]:[])]);
   const log=await fs.readFile(result.logPath,'utf8');
   if(!log.includes('MYCELIUM_CAPTURE_COMPLETE')||/Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Surface capture failed');
   if(![...log.matchAll(/VINE_PCG_INSTANCES (\d+) expected=(\d+)/g)].some(m=>+m[1]>0&&m[1]===m[2]))throw Error('Surface PCG mismatch');
   if(scenario===3&&!log.includes('VINE_PASSAGE PASS'))throw Error('Missing surface GPU passage');
   for(let i=0;i<3;i++) {
    const file=path.join(root,'Saved/JFA/surface-scenario-'+scenario+'-'+i+'.png');
    if(!await exists(file))throw Error('Missing surface image');
    if(args[1])await fs.copyFile(file,path.join(root,'Saved/JFA/surface-camera-'+args[1]+'-'+scenario+'-'+i+'.png'));
   }
   await fs.copyFile(path.join(root,'Saved/JFA/runtime-gpu.csv'),path.join(root,'Saved/JFA/surface-gpu-'+scenario+'.csv'));
  }
  return;
 }
 if(command==='capacity-materials') {
  const result=await runLogged(command,editor,[project,'-ExecutePythonScript='+path.join(root,'scripts/upgrade_plant_capacity.py'),'-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes('PLANT_CAPACITY_MATERIALS_PASS')||/LogPython: Error|Failed to compile Material/.test(log))throw Error('Plant capacity material upgrade failed');
  return result;
 }
 if(command==='art-create'||command==='cinema-create') {
  const result=await runLogged(command,editor,[project,'-ExecutePythonScript='+path.join(root,command==='cinema-create'?'scripts/create_understory.py':'scripts/create_garden.py'),'-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes(command==='cinema-create'?'CINEMA_SAVED':'VINE_GARDEN_SAVED')||/LogPython: Error|Failed to compile Material/.test(log))throw Error('Garden creation failed');
  return result;
 }
 if(command==='art-capture'||command==='cinema-capture') {
  const cinema=command==='cinema-capture',prefix=cinema?'cinema-':'art-';
  for(const scenario of (args.length?[Number(args[0])]:[1,2,3])){
   if(![1,2,3].includes(scenario))throw Error('Invalid garden scenario');
   for(let i=0;i<3;i++)await fs.rm(path.join(root,'Saved/JFA',prefix+'scenario-'+scenario+'-'+i+'.png'),{force:true});
   const result=await runLogged(prefix+'capture-'+scenario,editor,[project,cinema?'/Game/Maps/Understory':'/Game/Maps/VineGarden','-game','-windowed','-ForceRes',cinema?'-ResX=1920':'-ResX=1600',cinema?'-ResY=1080':'-ResY=1000','-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput','-JFACapture='+scenario,...(cinema&&args[1]?['-JFACamera='+Number(args[1])]:[])]);
   const log=await fs.readFile(result.logPath,'utf8');
   const pcg=[...log.matchAll(/VINE_PCG_INSTANCES (\d+) expected=(\d+)/g)].some(m=>Number(m[1])>0&&m[1]===m[2]);
   if(scenario===3&&!log.includes('VINE_PASSAGE PASS'))throw Error('Missing GPU passage assertion');
   if(!log.includes('MYCELIUM_CAPTURE_COMPLETE')||!pcg||/Fatal error|Failed to compile Material|missing usage flag|LogPCG: Error|LogPython: Error/.test(log))throw Error('Garden capture failed');
   for(let i=0;i<3;i++)if(!await exists(path.join(root,'Saved/JFA',prefix+'scenario-'+scenario+'-'+i+'.png')))throw Error('Missing garden frame');
   await fs.copyFile(path.join(root,'Saved/JFA/runtime-gpu.csv'),path.join(root,'Saved/JFA/'+prefix+'gpu-'+scenario+'.csv'));
   if(cinema&&args[1]){await fs.copyFile(path.join(root,'Saved/JFA','cinema-frames-'+scenario+'.csv'),path.join(root,'Saved/JFA','cinema-camera-'+args[1]+'-frames-'+scenario+'.csv'));}
   if(cinema&&args[1])for(let i=0;i<3;i++)await fs.copyFile(path.join(root,'Saved/JFA',prefix+'scenario-'+scenario+'-'+i+'.png'),path.join(root,'Saved/JFA','cinema-camera-'+args[1]+'-'+scenario+'-'+i+'.png'));
  }
  return;
 }
 if(command==='art-assets'||command==='cinema-assets') {
  const result=await runLogged(command,editor,[project,'-ExecutePythonScript='+path.join(root,command==='cinema-assets'?'scripts/inspect_cinematic_assets.py':'scripts/inspect_art_assets.py'),'-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes(command==='cinema-assets'?'CINEMA_ASSETS_PASS':'ART_ASSETS_PASS')||/LogPython: Error|Failed to compile Material|Failed to load.*\/Game\//.test(log))throw Error('Art asset validation failed');
  return result;
 }
 if(command==='create-level') {
  const result=await runLogged('create-level',editor,[project,'-ExecutePythonScript='+path.join(root,'scripts/create_level.py'),'-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes('MYCELIUM_EXHIBIT_SAVED')||log.includes('LogPython: Error')) throw Error('Exhibit generation failed; inspect '+result.logPath);
  return result;
 }
 if(command==='reopen'||command==='art-reopen'||command==='cinema-reopen') {
  const result=await runLogged(command,editor,[project,'-ExecutePythonScript='+path.join(root,command==='cinema-reopen'?'scripts/check_understory.py':command==='art-reopen'?'scripts/check_garden.py':'scripts/check_saved.py'),'-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes(command==='cinema-reopen'?'CINEMA_REOPEN_PASS':command==='art-reopen'?'VINE_REOPEN_PASS':'MYCELIUM_REOPEN_PASS')||/LogPython: Error|Failed to compile Material/.test(log))throw Error('Saved exhibit reopen failed');
  return result;
 }
 if(command==='recovery-input') {
  for(const name of ['before','removed','held','replant-young','replant-mature','organic-a','organic-b','held-again','capacity','capacity-max'])await fs.rm(path.join(root,'Saved/JFA/recovery-'+name+'.png'),{force:true});
  const result=await runLogged(command,editor,[project,args[0]==='planar'?'/Game/Maps/Mycelium':args[0]==='garden'?'/Game/Maps/VineGarden':'/Game/Maps/Understory','-game','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput','-JFARecoveryAudit','-JFACamera=2','-JFARecoverySeed=1729']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes('MYCELIUM_RECOVERY_COMPLETE PASS')||/Fatal error|Failed to compile Material|MYCELIUM_INPUT_ASSERT .*FAIL/.test(log))throw Error('Recovery input audit failed');
  if(!/LogD3D12RHI/.test(log)||/LogRHI.*NullRHI|Using Null RHI/i.test(log))throw Error('Recovery audit requires real D3D12');
  for(const name of ['before','removed','held','replant-young','replant-mature','organic-a','organic-b','held-again','capacity','capacity-max'])if(!await exists(path.join(root,'Saved/JFA/recovery-'+name+'.png')))throw Error('Missing recovery screenshot '+name);
  return result;
 }
 if(command==='input-audit'||command==='art-input'||command==='cinema-input') {
  const result=await runLogged(command,editor,[project,command==='cinema-input'?'/Game/Maps/Understory':command==='art-input'?'/Game/Maps/VineGarden':'/Game/Maps/Mycelium','-game','-windowed','-ForceRes','-ResX=1600','-ResY=1000','-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput','-JFAInputAudit']);
  const log=await fs.readFile(result.logPath,'utf8');
  if(!log.includes('MYCELIUM_INPUT_COMPLETE PASS')||/Fatal error|Failed to compile Material|MYCELIUM_INPUT_ASSERT .*FAIL/.test(log))throw Error('Live input audit failed');
  return result;
 }
 if(command==='capture') {
  const scenarios=args.length?[Number(args[0])]:[1,2,3];
  for(const scenario of scenarios){
   if(![1,2,3].includes(scenario))throw Error('Capture scenario must be 1, 2 or 3');
   for(let i=0;i<3;i++)await fs.rm(path.join(root,'Saved/JFA', 'scenario-'+scenario+'-'+i+'.png'),{force:true});
   const result=await runLogged('capture-'+scenario,editor,[project,'-game','-windowed','-ForceRes','-ResX=1600','-ResY=1000','-RenderOffscreen','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput','-JFACapture='+scenario]);
   const log=await fs.readFile(result.logPath,'utf8');
   if(!log.includes('MYCELIUM_CAPTURE_COMPLETE')||/Fatal error|Failed to compile Material/.test(log))throw Error('Incomplete or invalid capture '+scenario);
   for(let i=0;i<3;i++)if(!await exists(path.join(root,'Saved/JFA','scenario-'+scenario+'-'+i+'.png')))throw Error('Missing screenshot');
   await fs.copyFile(path.join(root,'Saved/JFA/runtime-gpu.csv'),path.join(root,'Saved/JFA/runtime-gpu-'+scenario+'.csv'));
   await fs.copyFile(path.join(root,'Saved/JFA/runtime-memory.txt'),path.join(root,'Saved/JFA/runtime-memory-'+scenario+'.txt'));
  }
  return;
 }
 if(command==='launch') {
  const child=spawn(editor,[project,'-ddc=InstalledNoZenLocalFallback','-unattended',...args],{cwd:root,windowsHide:false,detached:true,stdio:'ignore'});
  await new Promise((resolve,reject)=>{child.once('spawn',resolve);child.once('error',reject)});
  child.unref(); console.log('Editor PID '+child.pid);return;
 }
 if(command==='test') {
  const filter=args.includes('--filter')?args[args.indexOf('--filter')+1]:c.testPrefix;
  if(!filter?.startsWith('JFA.')) throw Error('Filter must start with JFA.');
  const report=path.join(root,'.harness/reports',Date.now()+'-'+filter.replaceAll('.','-'));
  await fs.mkdir(report,{recursive:true});
  const result=await runLogged('test',editor,[project,'-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosplash','-nosound','-d3d12','-RenderOffscreen','-NoLiveCoding','-stdout','-FullStdOutLogOutput','-ExecCmds=Automation RunTests '+filter,'-TestExit=Automation Test Queue Empty','-ReportExportPath='+report,'-abslog='+path.join(report,'UE.log')],{timeoutMs:1200000});
  const count=validateAutomation(await readJson(path.join(report,'index.json')),filter===c.testPrefix?c.requiredTestGroups:[filter]);
  const log=await fs.readFile(path.join(report,'UE.log'),'utf8');
  if(/LogRHI.*NullRHI|Using Null RHI/i.test(log)||! /LogD3D12RHI/.test(log)) throw Error('Real D3D12 RHI evidence missing');
  console.log('PASS '+count+' real-RHI Automation tests. Report: '+report);return {...result,report};
 }
 throw Error('Usage: node scripts/ue.mjs doctor|build|test [--filter JFA.CPU]|create-level|capture [1|2|3]|launch [UE arguments]');
}
if(process.argv[1]&&path.resolve(process.argv[1])===path.join(root,'scripts/ue.mjs')) ue(process.argv[2],process.argv.slice(3)).catch(e=>{console.error(e.message);process.exitCode=1});
