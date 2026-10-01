import fs from 'node:fs/promises';
import path from 'node:path';
import {root, config, readJson, exists, sourceFingerprint, runLogged, validateAutomation} from './lib/harness.mjs';

const mode = process.argv[2], c = await config();
const engine = await readJson(path.join(c.engineRoot, 'Engine/Build/Build.version'));
const version = `${engine.MajorVersion}.${engine.MinorVersion}.${engine.PatchVersion}-${engine.Changelist}`;
const fingerprint = await sourceFingerprint();
const file = path.join(root, '.harness/cinematic-baseline-state.json');
let state = await exists(file) ? await readJson(file) : {version, sourceFingerprint:fingerprint, runs:{}};
if (state.version !== version || state.sourceFingerprint !== fingerprint) throw Error('Baseline inputs changed: start a new baseline state, preserve previous evidence');
const steps = [
 ['planar-input','ue.mjs',['input-audit']], ['garden-input','ue.mjs',['art-input']],
 ['cinema-input','ue.mjs',['cinema-input']], ['surface-input','ue.mjs',['surface-input']],
 ['root-input','ue.mjs',['root-input']], ['recovery-input','ue.mjs',['recovery-input']],
 ['planar-reopen','ue.mjs',['reopen']], ['garden-reopen','ue.mjs',['art-reopen']],
 ['cinema-reopen','ue.mjs',['cinema-reopen']], ['surface-reopen','ue.mjs',['surface-reopen']],
 ['quality-audit','plant-quality.mjs',['audit']], ['timeline-audit','timeline.mjs',['audit']],
 ['timeline-reopen','timeline.mjs',['reopen']]
];
async function save(){await fs.writeFile(file, JSON.stringify(state,null,2)+'\n');}
async function passed(run){const r=await readJson(path.join(run.directory,'result.json'));if(r.exitCode!==0||r.timedOut||r.spawnError)throw Error('Failed command '+run.directory);return r;}
if(mode==='adopt') {
 const label=process.argv[3],directory=path.resolve(process.argv[4]);
 if(!['build','tests'].includes(label))throw Error('Can adopt only explicitly identified build/test commands');
 const r=await passed({directory});
 if(r.label!==(label==='tests'?'test':'build')||!r.args.includes(label==='tests'?'-d3d12':c.editorTarget))throw Error('Wrong adopted command');
 state.runs[label]={directory,logPath:r.logPath};
 if(label==='tests'){const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('LogD3D12RHI')||!log.includes(version.split('-')[0]))throw Error('Wrong test engine/RHI');const arg=r.args.find(a=>a.startsWith('-ReportExportPath='));if(!arg)throw Error('Missing Automation export');state.runs.tests.report=arg.slice('-ReportExportPath='.length);}
 await save();
} else if(mode==='run') {
 for(const [label,script,args] of steps){if(state.runs[label]){await passed(state.runs[label]);continue;}
  if(await sourceFingerprint()!==fingerprint)throw Error('Product changed during baseline');
  console.log(`BASELINE_START ${label}`);
  const r=await runLogged('cinematic-baseline-'+label,process.execPath,[path.join(root,'scripts',script),...args]);
  const log=await fs.readFile(r.logPath,'utf8');if(!log.includes('LogD3D12RHI')||/Using Null RHI|Fatal error/.test(log))throw Error('Missing real RHI or fatal error '+label);
  if(await sourceFingerprint()!==fingerprint)throw Error('Product changed during baseline');
  state.runs[label]=r;await save();console.log(`BASELINE_PASS ${label}`);
 }
} else if(mode==='verify') {
 for(const label of ['build','tests',...steps.map(x=>x[0])]){if(!state.runs[label])throw Error('Missing baseline '+label);await passed(state.runs[label]);}
 const count=validateAutomation(await readJson(path.join(state.runs.tests.report,'index.json')),c.requiredTestGroups);
 if(count<17)throw Error('Original tests missing');
 for(const [script,min] of [['plant-quality',41],['timeline',62]]){const s=await readJson(path.join(root,`.harness/${script}-state.json`));if(s.audit.sourceFingerprint!==fingerprint||s.audit.checks<min)throw Error('Stale/incomplete '+script);}
 if(await sourceFingerprint()!==fingerprint)throw Error('Product changed');
 console.log(`PASS cinematic baseline UE${version}: ${count} real D3D12 tests, old input/reopen and quality/timeline suites; not art acceptance`);
} else throw Error('Usage: cinematic-baseline.mjs adopt|run|verify');
