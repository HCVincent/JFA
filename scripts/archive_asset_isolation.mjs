import fs from 'node:fs/promises';
import path from 'node:path';
import {root,readJson,sourceFingerprint} from './lib/harness.mjs';
const base=path.join(root,'docs/evidence/ivy-asset-isolation'),result={date:'2026-10-02',artAccepted:false,sourceFingerprint:await sourceFingerprint(),runs:{},findings:['Original Crazy Ivy leaf kit is eight two-triangle cards, not high-poly leaves.','Replacing assets on exactly frozen LivingVines geometry did not resolve canopy morphology.','Original reference scene has 22 generators removed in a separate temporary copy; three original supports and seed sets receive LivingVines.','Uniform mesh sampling explodes on mixed edge lengths. Temporary diagnostic spacing is wall/halo60cm and house480cm; original surface is retained.','Visual review exposed inward growth despite 15 pipeline checks. Imported triangle cross products oppose actual render normals for all 96/1416/1000 wall/halo/house triangles. Normal-orientation fix is pending.']};
for(const mode of ['capture','scene-capture']){
 const r=await readJson(path.join(root,'.harness/asset-isolation-'+mode+'.json')),actual=await readJson(path.join(r.directory,'result.json'));
 if(actual.exitCode!==0||actual.timedOut)throw Error('Invalid '+mode);
 const dir=path.join(base,mode==='capture'?'asset-only':'scene-before-normal-fix');await fs.mkdir(dir,{recursive:true});
 for(const f of await fs.readdir(r.artifacts))await fs.copyFile(path.join(r.artifacts,f),path.join(dir,f));
 await fs.copyFile(r.logPath,path.join(dir,'output.log'));await fs.copyFile(path.join(r.directory,'result.json'),path.join(dir,'result.json'));
 result.runs[mode]={...r,...actual};
}
for(const f of ['assets.json','scene-fields.json','scene-meshes.json'])await fs.copyFile(path.join(root,'Saved/IvyAssetIsolation',f),path.join(base,f));
await fs.writeFile(path.join(base,'diagnosis.json'),JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify({sourceFingerprint:result.sourceFingerprint,artAccepted:false}));
