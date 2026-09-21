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
 if(command==='build') return runLogged('build',dotnet,[ubt,c.editorTarget,'Win64','Development','-Project='+project,'-WaitMutex','-NoHotReloadFromIDE','-MaxParallelActions=4','-NoUBA'],{cwd:path.join(e,'Engine/Source'),env:{UBA_ROOT:path.join(root,'.harness/uba')}});
 if(command==='create-level') return runLogged('create-level',path.join(e,'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'),[project,'-run=pythonscript','-script='+path.join(root,'scripts/create_level.py'),'-AllowCommandletRendering','-ddc=InstalledNoZenLocalFallback','-d3d12','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput']);
 if(command==='launch') {
  const child=spawn(editor,[project,'-ddc=InstalledNoZenLocalFallback',...args],{cwd:root,windowsHide:true,detached:true,stdio:'ignore'});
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
 throw Error('Usage: node scripts/ue.mjs doctor|build|test [--filter JFA.CPU]|launch [UE arguments]');
}
if(process.argv[1]&&path.resolve(process.argv[1])===path.join(root,'scripts/ue.mjs')) ue(process.argv[2],process.argv.slice(3)).catch(e=>{console.error(e.message);process.exitCode=1});
