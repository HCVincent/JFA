import fs from 'node:fs/promises';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {root} from './lib/harness.mjs';
const src='D:/DOWNLOADS/Crazy_Ivy_58/Plugins/CrazyIvy_UE58/Content/Statics';
const dst=path.join(root,'Plugins/CrazyIvyReference');
const rows=[];
async function walk(dir){for(const ent of await fs.readdir(dir,{withFileTypes:true})){
 const from=path.join(dir,ent.name);if(ent.isDirectory()){await walk(from);continue;}if(!ent.isFile())throw Error('Unexpected reference entry '+from);
 const relative=path.relative(src,from),to=path.join(dst,'Content/Statics',relative),data=await fs.readFile(from);
 await fs.mkdir(path.dirname(to),{recursive:true});
 try{const existing=await fs.readFile(to);if(!existing.equals(data))throw Error('Refusing to overwrite modified reference asset '+to);}catch(e){if(e.code!=='ENOENT')throw e;await fs.writeFile(to,data);}
 rows.push({source:from,destination:path.relative(root,to).replaceAll('\\','/'),bytes:data.length,sha256:createHash('sha256').update(data).digest('hex')});
}}
await walk(src);
await fs.writeFile(path.join(dst,'CrazyIvy.uplugin'),JSON.stringify({FileVersion:3,Version:1,VersionName:'asset-isolation-study',FriendlyName:'Crazy Ivy Reference Assets',Description:'Content-only local diagnostic copy for LivingVines controlled comparison. No Crazy Ivy generator module.',Category:'Diagnostics',CanContainContent:true,EnabledByDefault:true},null,2)+'\n');
await fs.mkdir(path.join(root,'docs/evidence/ivy-asset-isolation'),{recursive:true});
await fs.writeFile(path.join(root,'docs/evidence/ivy-asset-isolation/migration.json'),JSON.stringify({date:'2026-10-02',scope:'Statics only. Source package and review project remain read-only; no generator code or Blueprint copied.',files:rows},null,2)+'\n');
console.log(JSON.stringify({files:rows.length,bytes:rows.reduce((a,r)=>a+r.bytes,0)}));
