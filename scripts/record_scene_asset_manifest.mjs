import fs from 'node:fs/promises';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {root} from './lib/harness.mjs';
const source='D:/DOWNLOADS/Crazy_Ivy_58/Plugins/CrazyIvy_UE58/Content/Crazy_Ivy_Demo';
const destination=path.join(root,'Plugins/CrazyIvyReference/Content/Crazy_Ivy_Demo'),files=[];
async function walk(dir){for(const entry of await fs.readdir(dir,{withFileTypes:true})){
 const file=path.join(dir,entry.name);if(entry.isDirectory()){await walk(file);continue;}
 if(!entry.isFile())throw Error('Unexpected reference entry');
 const src=path.join(source,path.relative(destination,file)),data=await fs.readFile(file);
 if(!(await fs.readFile(src)).equals(data))throw Error('Reference asset differs from original '+file);
 files.push({source:src,destination:path.relative(root,file).replaceAll('\\','/'),bytes:data.length,sha256:createHash('sha256').update(data).digest('hex')});
}}
await walk(destination);
await fs.writeFile(path.join(root,'docs/evidence/ivy-asset-isolation/scene-assets.json'),JSON.stringify({date:'2026-10-02',scope:'Original scenery only; unstripped root map excluded. Stripped and replacement maps live under /Game/Diagnostics/CrazyIvy.',files},null,2)+'\n');
console.log(JSON.stringify({files:files.length,bytes:files.reduce((a,f)=>a+f.bytes,0)}));
