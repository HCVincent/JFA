import path from 'node:path';
import fs from 'node:fs/promises';
import {root,readJson,artifact,validateState,sourceFingerprint,validateAcceptance,runLogged} from './lib/harness.mjs';
import {ue} from './ue.mjs';
try {
 const args=process.argv.slice(2);
 if(args.includes('--fingerprint')) console.log(await sourceFingerprint());
 else {
  for(const file of ['AGENTS.md','README.md','progress.md','session-handoff.md','init.cmd','docs/PRODUCT.md','docs/ARCHITECTURE.md','docs/VERIFICATION.md']) await artifact(root,file);
  for(const file of ['harness.config.json','harness.local.example.json']) await readJson(path.join(root,file));
  const count=await validateState(await readJson(path.join(root,'feature_list.json')),root);
  for(const file of ['scripts/lib/harness.mjs','scripts/ue.mjs','scripts/verify.mjs','scripts/harness.test.mjs','scripts/plugin.mjs','scripts/support.mjs','scripts/art-direction.mjs','scripts/plant-quality.mjs','scripts/static-bake.mjs','scripts/timeline.mjs','scripts/cinematic-baseline.mjs','scripts/cinematic-study.mjs','scripts/natural-skeleton.mjs','scripts/ivy-foliage.mjs','scripts/archive_ivy_foliage.mjs']) await runLogged('syntax',process.execPath,['--check',file]);
  await runLogged('harness-tests',process.execPath,['--test','scripts/harness.test.mjs','scripts/ivy-visual-gate.test.mjs']);
  for(const file of ['scripts/contact-canopy.mjs','scripts/leaf-study.mjs','scripts/archive_contact.mjs'])await runLogged('syntax',process.execPath,['--check',file]);
  console.log('PASS harness: '+count+' features. This is NOT product acceptance.');
  if(!args.includes('--harness')) {
   await ue('build'); await ue('test'); await ue('input-audit'); await ue('reopen'); await ue('art-input'); await ue('art-reopen'); await ue('cinema-input'); await ue('cinema-reopen'); await ue('recovery-input'); await ue('surface-input'); await ue('root-input'); await ue('surface-reopen');
   await runLogged('plugin-acceptance',process.execPath,['scripts/plugin.mjs','verify']);
   await runLogged('support-acceptance',process.execPath,['scripts/support.mjs','verify']);
   await runLogged('art-direction-acceptance',process.execPath,['scripts/art-direction.mjs','verify']);
   await runLogged('plant-quality-acceptance',process.execPath,['scripts/plant-quality.mjs','verify']);
   await runLogged('static-bake-acceptance',process.execPath,['scripts/static-bake.mjs','verify']);
   await runLogged('timeline-acceptance',process.execPath,['scripts/timeline.mjs','verify']);
   await runLogged('ivy-foliage-acceptance',process.execPath,['scripts/ivy-foliage.mjs','verify']);
   await runLogged('ivy-contact-acceptance',process.execPath,['scripts/contact-canopy.mjs','verify']);
   const c=await readJson(path.join(root,'harness.config.json'));
   await validateAcceptance(await readJson(path.join(root,c.acceptance)));
   await validateAcceptance(await readJson(path.join(root,'docs/evidence/art-acceptance.json')));
   await validateAcceptance(await readJson(path.join(root,'docs/evidence/cinematic-acceptance.json')));
   await validateAcceptance(await readJson(path.join(root,'docs/evidence/surface-acceptance.json')));
   const state=await readJson(path.join(root,'feature_list.json'));
   if(state.features.some(f=>f.id!=='feat-007'&&f.status!=='done')) throw Error('Product features remain incomplete');
   console.log('PASS full product verification');
  }
 }
} catch(e) {console.error('FAIL: '+e.message);process.exitCode=1;}
