import fs from 'node:fs/promises';
import path from 'node:path';
import {root,readJson,sourceFingerprint} from './lib/harness.mjs';
const base=path.join(root,'docs/evidence/ivy-exploring');await fs.mkdir(base,{recursive:true});
const result={date:'2026-10-02',artAccepted:false,sourceFingerprint:await sourceFingerprint(),runs:{},limitations:['Attached exploring scaffold only; no free flight, gravity or reattachment.','Original competitor cards/materials remain frozen appearance comparisons.','Current isolated host/Cook and cinematic art acceptance remain incomplete.','Static snapshot is the actual 10-second state; it is not proof that all later branches have matured.']};
for(const mode of ['whole-audit','bake','bake-reopen']){
 const r=await readJson(path.join(root,'.harness/exploring-study-'+mode+'.json')),actual=await readJson(path.join(r.directory,'result.json'));
 const log=await fs.readFile(r.logPath,'utf8');
 if(actual.exitCode!==0||actual.timedOut||!log.includes('IVY_CANOPY_PREVIEW_COMPLETE PASS')||/LIVING_VINES_ASSERT .*FAIL/.test(log))throw Error('Failed '+mode);
 const dest=path.join(base,mode);await fs.mkdir(dest,{recursive:true});await fs.cp(r.artifacts,dest,{recursive:true});
 await fs.copyFile(r.logPath,path.join(dest,'output.log'));await fs.copyFile(path.join(r.directory,'result.json'),path.join(dest,'result.json'));
 result.runs[mode]={...r,...actual,checks:[...log.matchAll(/LIVING_VINES_ASSERT .* PASS/g)].length};
}
const raw={build:'.harness/runs/2026-10-01T20-31-28-600Z-build-47338e4d',test:'.harness/runs/2026-10-01T20-32-15-258Z-test-40c1196a'};
for(const [name,dir] of Object.entries(raw)){
 const r=await readJson(path.join(root,dir,'result.json'));if(r.exitCode!==0||r.timedOut)throw Error('Failed '+name);
 const dest=path.join(base,name);await fs.mkdir(dest,{recursive:true});await fs.copyFile(r.logPath,path.join(dest,'output.log'));await fs.copyFile(path.join(root,dir,'result.json'),path.join(dest,'result.json'));result.runs[name]=r;
}
await fs.copyFile(path.join(root,'.harness/reports/1790886735258-JFA-/index.json'),path.join(base,'automation-tests.json'));
result.scene=await readJson(path.join(root,'docs/evidence/ivy-asset-isolation/scene-exploring/checkpoint.json'));
await fs.writeFile(path.join(base,'checkpoint.json'),JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify({sourceFingerprint:result.sourceFingerprint,artAccepted:false,checks:result.runs['whole-audit'].checks,cold:result.runs['bake-reopen'].comparison}));
