import fs from 'node:fs/promises';
import path from 'node:path';
import {createHash} from 'node:crypto';
export async function ivyVisualArtifacts(directory) {
  const artifacts=[];
  async function walk(dir,prefix='') {
    for(const item of (await fs.readdir(dir,{withFileTypes:true})).sort((a,b)=>a.name.localeCompare(b.name))) {
      const file=path.join(dir,item.name),relative=prefix+item.name;
      if(item.isDirectory())await walk(file,relative+'/');
      else if(/\.(png|mp4)$/.test(item.name))artifacts.push({path:relative,sha256:createHash('sha256').update(await fs.readFile(file)).digest('hex')});
    }
  }
  await walk(directory);return artifacts;
}
// Archiving successful runs cannot approve art. A separate, explicit review
// must name the exact product and every image/video inspected for that review.
export function ivyVisualDecision(review, fingerprint, artifacts) {
  if (!review || review.sourceFingerprint !== fingerprint)
    return {passed:false,status:'pending',reason:'No review for this product fingerprint'};
  if (review.status !== 'approved')
    return {passed:false,status:review.status === 'rejected' ? 'rejected' : 'pending',reason:review.reason || 'Visual review incomplete'};
  if (!review.reviewer || !review.reviewedAt || !review.conclusion || !artifacts.length)
    return {passed:false,status:'pending',reason:'Incomplete explicit visual review'};
  if(review.artifacts?.length!==artifacts.length || new Set(review.artifacts.map(a=>a.path)).size!==artifacts.length)
    return {passed:false,status:'pending',reason:'Reviewed artifact set changed'};
  for (const artifact of artifacts) {
    if (!review.artifacts?.some(a=>a.path===artifact.path && a.sha256===artifact.sha256))
      return {passed:false,status:'pending',reason:'Review does not match '+artifact.path};
  }
  return {passed:true,status:'approved',reason:review.conclusion};
}
