import fs from 'node:fs/promises';
import path from 'node:path';
import {root,config,readJson,exists,runLogged,sourceFingerprint} from './lib/harness.mjs';
const c=await config(),e=c.engineRoot,command=process.argv[2];
const editor=path.join(e,'Engine/Binaries/Win64/UnrealEditor.exe'),project=path.join(root,c.uproject);
const dotnet=path.join(e,'Engine/Binaries/ThirdParty/DotNet/10.0/win-x64/dotnet.exe');
const ubt=path.join(e,'Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll');
const uat=path.join(e,'Engine/Binaries/DotNET/AutomationTool/AutomationTool.dll');
const common=['-RenderOffscreen','-d3d12','-ddc=InstalledNoZenLocalFallback','-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput'];
const statePath=path.join(root,'.harness/plugin-state.json');
// Large disposable hosts can live on a separate drive without moving the repo.
const artifactRoot=process.env.JFA_VALIDATION_ROOT?path.resolve(process.env.JFA_VALIDATION_ROOT):path.join(root,'.harness');
let state=await exists(statePath)?await readJson(statePath):{};
const save=async()=>{const temp=statePath+'.tmp';await fs.writeFile(temp,JSON.stringify(state,null,2)+'\n');await fs.rename(temp,statePath);};
const env={UE_SDKS_ROOT:path.join(root,'.harness/sdk'),UBA_ROOT:path.join(root,'.harness/uba')};
async function audit(label,executable,args,saved){
 for(const f of ['audit.txt','grown.png','cleared.png','replant-young.png','recovered.png'])await fs.rm(path.join(saved,'LivingVines',f),{force:true});
 const result=await runLogged(label,executable,[...args,'-LivingVinesAudit','-benchmark','-fps=60','-usefixedtimestep','-windowed','-ForceRes','-ResX=1920','-ResY=1080',...common],{timeoutMs:240000});
 const log=await fs.readFile(result.logPath,'utf8');
 if(!log.includes('LIVING_VINES_COMPLETE PASS')||!log.includes('LogD3D12RHI')||/LIVING_VINES_ASSERT .*FAIL|Fatal error|Failed to compile Material|LogPCG: Error/.test(log))throw Error('Plugin real GPU audit failed: '+result.logPath);
 for(const f of ['audit.txt','grown.png','cleared.png','replant-young.png','recovered.png'])if(!await exists(path.join(saved,'LivingVines',f)))throw Error('Missing '+f);
 return {...result,saved,checks:[...log.matchAll(/LIVING_VINES_ASSERT .* PASS/g)].length};
}
const startedFingerprint=await sourceFingerprint();
try {
 if(command==='assets'){
 const result=await runLogged('plugin-assets',editor,[project,'/Engine/Maps/Entry','-ExecutePythonScript='+path.join(root,'scripts/create_plugin_assets.py'),...common]);const log=await fs.readFile(result.logPath,'utf8');if(!log.includes('LIVING_VINES_ASSETS_PASS')||/LogPython: Error|Failed to compile Material/.test(log))throw Error('Plugin assets failed');state.assets=result;
 } else if(command==='audit')state.audit=await audit('plugin-audit',editor,[project,'/LivingVines/Examples/LV_Example','-game'],path.join(root,'Saved'));
 else if(command==='reopen'){
 const target=state.host?path.join(state.host,'LivingVinesHost.uproject'):project;
 state.reopen=await runLogged('plugin-reopen',editor,[target,'-ExecutePythonScript='+path.join(root,'scripts/check_plugin.py'),...common]);
 const log=await fs.readFile(state.reopen.logPath,'utf8');if(!log.includes('LIVING_VINES_REOPEN_PASS')||/LogPython: Error|Failed to compile Material/.test(log))throw Error('Plugin reopen/dependency audit failed');
 } else if(command==='build-plugin'){
 const stamp=Date.now();state.pluginPackage=path.join(artifactRoot,'LivingVines-package-'+stamp);
 state.pluginSource=path.join(artifactRoot,'LivingVines-source-'+stamp,'LivingVines');
 const pluginRoot=path.join(root,'Plugins/LivingVines');
 await fs.cp(pluginRoot,state.pluginSource,{recursive:true,filter:p=>!['Binaries','Intermediate','Saved','DerivedDataCache','.vs'].includes(path.relative(pluginRoot,p).split(path.sep)[0])});
 await save();
 state.buildPlugin=await runLogged('plugin-build-package',dotnet,[uat,'BuildPlugin','-Plugin='+path.join(state.pluginSource,'LivingVines.uplugin'),'-Package='+state.pluginPackage,'-TargetPlatforms=Win64','-HostPlatforms=Win64','-unattended'],{cwd:path.join(e,'Engine'),env,timeoutMs:1800000});
 } else if(command==='prepare-host'){
 if(!state.buildPlugin)throw Error('Run build-plugin first');
 state.host=path.join(artifactRoot,'LivingVinesHost-'+Date.now());
 const h=state.host;await fs.mkdir(path.join(h,'Source/LivingVinesHost'),{recursive:true});await fs.mkdir(path.join(h,'Config'),{recursive:true});
 await fs.cp(state.pluginPackage,path.join(h,'Plugins/LivingVines'),{recursive:true,filter:p=>path.basename(p)!=='HostProject'});
 await fs.writeFile(path.join(h,'LivingVinesHost.uproject'),JSON.stringify({FileVersion:3,EngineAssociation:'5.8',Category:'',Description:'Isolated Living Vines acceptance host',Modules:[{Name:'LivingVinesHost',Type:'Runtime',LoadingPhase:'Default'}],Plugins:[{Name:'LivingVines',Enabled:true},{Name:'PythonScriptPlugin',Enabled:true}]},null,2));
 for(const kind of ['','Editor'])await fs.writeFile(path.join(h,'Source/LivingVinesHost'+kind+'.Target.cs'),'using UnrealBuildTool;\npublic class LivingVinesHost'+kind+'Target : TargetRules {public LivingVinesHost'+kind+'Target(TargetInfo T):base(T){Type=TargetType.'+(kind||'Game')+';DefaultBuildSettings=BuildSettingsVersion.V7;IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_8;ExtraModuleNames.Add("LivingVinesHost");}}');
 await fs.writeFile(path.join(h,'Source/LivingVinesHost/LivingVinesHost.Build.cs'),'using UnrealBuildTool;public class LivingVinesHost:ModuleRules{public LivingVinesHost(ReadOnlyTargetRules T):base(T){PrivateIncludePaths.Add(ModuleDirectory);PCHUsage=PCHUsageMode.NoSharedPCHs;PrivatePCHHeaderFile="HostPCH.h";PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","LivingVinesRuntime","RenderCore","RHI","PCG","ProceduralMeshComponent","LevelSequence","MovieScene","MovieSceneTracks"});if(T.bBuildEditor)PrivateDependencyModuleNames.Add("LivingVinesEditor");}}');
 await fs.writeFile(path.join(h,'Source/LivingVinesHost/HostPCH.h'),'#pragma once\n#include "CoreMinimal.h"\n');
 let module=await fs.readFile(path.join(root,'Source/JFA/JFA.cpp'),'utf8');module=module.replaceAll('FJFAModule','FLivingVinesHostModule').replace('FLivingVinesHostModule,JFA,"JFA"','FLivingVinesHostModule,LivingVinesHost,"LivingVinesHost"');await fs.writeFile(path.join(h,'Source/LivingVinesHost/LivingVinesHost.cpp'),module);
 for(const name of ['LivingVinesAudit.h','LivingVinesAudit.cpp','LivingVinesArtAudit.cpp','LivingVinesQualityAudit.cpp','LivingVinesBakeAudit.cpp','LivingVinesTimelineAudit.cpp','LivingVinesCinematicStudy.cpp','LivingVinesIvyFoliageAudit.cpp','LivingVinesAssetIsolation.inl'])await fs.copyFile(path.join(root,'scripts/plugin-host',name),path.join(h,'Source/LivingVinesHost',name));
 await fs.writeFile(path.join(h,'Config/DefaultEngine.ini'),'[/Script/EngineSettings.GameMapsSettings]\nEditorStartupMap=/LivingVines/Examples/LV_Example\nGameDefaultMap=/LivingVines/Examples/LV_Example\nGlobalDefaultGameMode=/Script/Engine.GameModeBase\n\n[/Script/WindowsTargetPlatform.WindowsTargetSettings]\nDefaultGraphicsRHI=DefaultGraphicsRHI_DX12\n+D3D12TargetedShaderFormats=PCD3D_SM6\n\n[/Script/Engine.RendererSettings]\nr.DefaultFeature.AutoExposure=False\nr.DefaultFeature.MotionBlur=False\nr.AntiAliasingMethod=2\nr.DynamicGlobalIlluminationMethod=0\nr.ReflectionMethod=0\n\n[DevOptions.Shaders]\nNumUnusedShaderCompilingThreads=20\nNumUnusedShaderCompilingThreadsDuringGame=20\nShaderCompilerCoreCountThreshold=32\n');
 await fs.writeFile(path.join(h,'Config/DefaultGame.ini'),'[/Script/UnrealEd.ProjectPackagingSettings]\n+MapsToCook=(FilePath="/LivingVines/Examples/LV_Example")\n+MapsToCook=(FilePath="/LivingVines/Examples/LV_Support")\n+MapsToCook=(FilePath="/LivingVines/Examples/LV_ArtDirection")\n+MapsToCook=(FilePath="/LivingVines/Examples/LV_BotanicalStudy")\n+MapsToCook=(FilePath="/LivingVines/Examples/LV_BakedStudy")\n+MapsToCook=(FilePath="/LivingVines/Examples/LV_TimelineStudy")\n+MapsToCook=(FilePath="/LivingVines/Examples/CinematicStudy/LV_IvyFoliage")\n+MapsToCook=(FilePath="/LivingVines/Examples/CinematicStudy/LV_IvyCanopy")\n+MapsToCook=(FilePath="/LivingVines/Examples/CinematicStudy/LV_IvyCourtyard")\n+MapsToCook=(FilePath="/LivingVines/Examples/CinematicStudy/LV_CanopySupports")\nbUseIoStore=True\nbUseZenStore=False\nbUsePakFile=True\n');
 console.log('Fresh host: '+h);
 } else if(command==='host-build'){
 if(!state.host)throw Error('Run prepare-host');state.hostBuild=await runLogged('plugin-host-build',dotnet,[ubt,'LivingVinesHostEditor','Win64','Development','-Project='+path.join(state.host,'LivingVinesHost.uproject'),'-WaitMutex','-NoHotReloadFromIDE','-MaxParallelActions=4','-NoUBA'],{cwd:path.join(e,'Engine/Source'),env});
 } else if(command==='host-audit')state.hostAudit=await audit('plugin-host-audit',editor,[path.join(state.host,'LivingVinesHost.uproject'),'/LivingVines/Examples/LV_Example','-game'],path.join(state.host,'Saved'));
 else if(command==='package-host'){
 state.gamePackage=path.join(artifactRoot,'LivingVines-game-'+Date.now());await save();
 state.packageHost=await runLogged('plugin-package-host',dotnet,[uat,'BuildCookRun','-project='+path.join(state.host,'LivingVinesHost.uproject'),'-noP4','-unattended','-platform=Win64','-clientconfig=Development','-build','-cook','-stage','-pak','-iostore','-archive','-archivedirectory='+state.gamePackage,'-map=/LivingVines/Examples/LV_Example+/LivingVines/Examples/LV_Support+/LivingVines/Examples/LV_ArtDirection+/LivingVines/Examples/LV_BotanicalStudy+/LivingVines/Examples/LV_BakedStudy+/LivingVines/Examples/LV_TimelineStudy+/LivingVines/Examples/CinematicStudy/LV_IvyFoliage+/LivingVines/Examples/CinematicStudy/LV_IvyCanopy+/LivingVines/Examples/CinematicStudy/LV_IvyCourtyard+/LivingVines/Examples/CinematicStudy/LV_CanopySupports','-ddc=InstalledNoZenLocalFallback','-utf8output','-UbtArgs=-MaxParallelActions=4 -NoUBA'],{cwd:path.join(e,'Engine'),env,timeoutMs:2400000});
 } else if(command==='package-audit')state.packagedAudit=await audit('plugin-packaged-audit',path.join(state.gamePackage,'Windows/LivingVinesHost.exe'),[],path.join(state.gamePackage,'Windows/LivingVinesHost/Saved'));
 else if(command==='verify'){
 for(const key of ['assets','audit','buildPlugin','hostBuild','reopen','hostAudit','packageHost','packagedAudit'])if(!state[key])throw Error('Missing executed plugin evidence '+key);
 const current=await sourceFingerprint();
 for(const key of ['audit','buildPlugin','hostBuild','reopen','hostAudit','packageHost','packagedAudit']){
  if(state[key].sourceFingerprint!==current)throw Error('Stale plugin evidence '+key);
  const run=await readJson(path.join(state[key].directory,'result.json'));if(run.exitCode!==0||run.timedOut||run.spawnError)throw Error('Failed evidence '+key);
 }
 for(const key of ['audit','hostAudit','packagedAudit'])if(state[key].checks<29)throw Error('Missing runtime assertions '+key);
 console.log('PASS plugin installation + fresh host + packaged D3D12 acceptance');
 } else throw Error('Unknown plugin command '+command);
 const key={assets:'assets',audit:'audit','build-plugin':'buildPlugin',reopen:'reopen','host-build':'hostBuild','host-audit':'hostAudit','package-host':'packageHost','package-audit':'packagedAudit'}[command];
 if(key){const completedFingerprint=await sourceFingerprint();if(command!=='assets'&&completedFingerprint!==startedFingerprint)throw Error('Product changed during '+command);state[key].sourceFingerprint=completedFingerprint;}
 await save();
}catch(err){console.error(err);process.exitCode=1;}
