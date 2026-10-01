import fs from 'node:fs/promises';
import path from 'node:path';
import {root,readJson} from './lib/harness.mjs';
const label=process.argv[2];
if(!['scene-after-normal-fix','scene-adaptive','scene-exploring-first','scene-exploring'].includes(label))throw Error('Explicit diagnostic checkpoint required');
const r=await readJson(path.join(root,'.harness/asset-isolation-scene-capture.json'));
const actual=await readJson(path.join(r.directory,'result.json'));
if(actual.exitCode!==0||actual.timedOut)throw Error('Invalid capture');
const base=path.join(root,'docs/evidence/ivy-asset-isolation'),dest=path.join(base,label);
await fs.mkdir(dest,{recursive:false}); // Never silently replace an earlier comparison.
for(const f of await fs.readdir(r.artifacts))await fs.copyFile(path.join(r.artifacts,f),path.join(dest,f));
await fs.copyFile(r.logPath,path.join(dest,'output.log'));
await fs.copyFile(path.join(r.directory,'result.json'),path.join(dest,'result.json'));
await fs.copyFile(path.join(root,'Saved/IvyAssetIsolation',label.startsWith('scene-exploring')?'exploring-fields.json':'scene-fields.json'),path.join(dest,'scene-fields.json'));
await fs.writeFile(path.join(dest,'checkpoint.json'),JSON.stringify({date:'2026-10-02',artAccepted:false,...r,...actual},null,2)+'\n');
console.log(dest);
