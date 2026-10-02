import fs from 'node:fs/promises';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {root,readJson,sourceFingerprint} from './lib/harness.mjs';
const dir=path.join(root,'docs/evidence/ivy-contact'),fingerprint=await sourceFingerprint();
await fs.mkdir(dir,{recursive:true});
const mapping={build:'contact-build',tests:'contact-tests',capture:'contact-capture',runtime:'contact-study-whole-audit',bakeReopen:'contact-study-bake-reopen',legacy:'leaf-study-whole-audit'};
const runs={};
for(const [key,name] of Object.entries(mapping)){
 const state=await readJson(path.join(root,'.harness',name+'.json'));
 if(state.sourceFingerprint!==fingerprint)throw Error('Stale archive source: '+key);
 const dest=path.join(dir,'runs',key);await fs.mkdir(dest,{recursive:true});
 const result=await readJson(path.join(state.directory,'result.json'));if(result.exitCode!==0||result.timedOut||result.spawnError)throw Error('Failed '+key);
 for(const f of ['result.json','output.log'])await fs.copyFile(path.join(state.directory,f),path.join(dest,f));
 runs[key]={directory:'runs/'+key,sourceFingerprint:state.sourceFingerprint,originalDirectory:state.directory};
 if(key==='capture')await fs.cp(state.artifacts,path.join(dir,'capture'),{recursive:true});
 if(key==='runtime')await fs.cp(state.artifacts,path.join(dir,'runtime'),{recursive:true});
 if(key==='bakeReopen')await fs.cp(state.artifacts,path.join(dir,'bake'),{recursive:true});
 if(key==='tests'){await fs.mkdir(path.join(dir,'tests'),{recursive:true});await fs.copyFile(path.join(state.report,'index.json'),path.join(dir,'tests/index.json'));}
}
const artifacts=[];
async function walk(current,prefix=''){
 for(const e of await fs.readdir(current,{withFileTypes:true})){const rel=prefix+e.name;if(e.isDirectory())await walk(path.join(current,e.name),rel+'/');
 else if(/\.(png|csv)$/.test(e.name)||e.name==='comparison.json')artifacts.push({path:rel,sha256:createHash('sha256').update(await fs.readFile(path.join(current,e.name))).digest('hex')});}
}
await walk(dir);
const checkpoint={recordedAt:new Date().toISOString(),engineVersion:'5.8.3',sourceFingerprint:fingerprint,baseline:'4179dc5',technicalPassed:true,artApproved:false,runs,artifacts,limitations:['Current independent host/Cook not rerun; previous acceptance remains historical.','Shape and local layering improved; dense reference coverage and cinematic presentation remain unaccepted.','Leaf carrier vertex depth includes masked regions and is diagnostic, not proof of visible intersections.']};
await fs.writeFile(path.join(dir,'checkpoint.json'),JSON.stringify(checkpoint,null,2)+'\n');
console.log('Archived contact evidence; art decision is intentionally separate.');
