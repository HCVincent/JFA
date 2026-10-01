import fs from 'node:fs/promises';
import path from 'node:path';
import {root,readJson,sourceFingerprint} from './lib/harness.mjs';
const base=path.join(root,'docs/evidence/ivy-asset-isolation');
const runs={
 build:'.harness/runs/2026-10-01T19-27-18-438Z-build-2ab6358e',
 test:'.harness/runs/2026-10-01T19-28-42-016Z-test-6d6a837a',
 normalBuild:'.harness/runs/2026-10-01T19-19-00-078Z-build-7e441ecb',
 normalTest:'.harness/runs/2026-10-01T19-22-51-990Z-test-a24292e4',
 legacy:'.harness/runs/2026-10-01T19-51-33-680Z-ivy-canopy-audit-f4356e87',
 adaptive30cmFailure:'.harness/runs/2026-10-01T19-29-05-588Z-asset-isolation-create_crazy_scene_comparison.py-b7ffe2dc',
 adaptiveScene:'.harness/runs/2026-10-01T19-29-54-664Z-asset-isolation-create_crazy_scene_comparison.py-d0c79838'
};
const result={date:'2026-10-02',artAccepted:false,sourceFingerprint:await sourceFingerprint(),runs:{},limitations:['Current isolated host and Cook not verified.','Reference original no-wind materials are frozen appearance comparisons, not GPU development-ready replacements.','House at 30 cm exceeds unchanged node limit; actual house graph uses 60 cm.','Complete hollow-pipe acceptance, free hanging and reattachment remain unfinished.']};
for(const [name,dir] of Object.entries(runs)){
 const r=await readJson(path.join(root,dir,'result.json')),log=await fs.readFile(r.logPath,'utf8');
 const failed=name.endsWith('Failure');
 if(failed&&!log.includes('Graph exceeds 32768 nodes'))throw Error('Expected failure missing');
 if(!failed&&(r.exitCode!==0||r.timedOut||/Fatal error|LogPython: Error/.test(log)))throw Error('Invalid '+name);
 const dest=path.join(base,'validation',name);await fs.mkdir(dest,{recursive:true});
 await fs.copyFile(r.logPath,path.join(dest,'output.log'));await fs.copyFile(path.join(root,dir,'result.json'),path.join(dest,'result.json'));
 result.runs[name]={...r,semanticStatus:failed?'expected-recorded-failure':'passed',checks:[...log.matchAll(/LIVING_VINES_ASSERT .* PASS/g)].length};
}
await fs.copyFile(path.join(root,'.harness/reports/1790882922015-JFA-/index.json'),path.join(base,'validation/automation-tests.json'));
await fs.writeFile(path.join(base,'checkpoint.json'),JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify({sourceFingerprint:result.sourceFingerprint,artAccepted:false}));
