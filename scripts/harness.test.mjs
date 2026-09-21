import {test} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import os from 'node:os';
import path from 'node:path';
import {validateAutomation,validateState,inside,sourceFingerprint,validateAcceptance} from './lib/harness.mjs';
const feature=(id,status='not-started',dependencies=[])=>({id,name:id,description:'behavior',status,dependencies,verification:{command:'test',acceptance:['behavior']},requiredEvidence:['test'],evidence:[]});
test('reject zero, failed, incomplete and missing-group reports',()=>{
 for(const r of [{tests:[]},{tests:[{fullTestPath:'JFA.GPU.Check',state:'Fail'}]},{tests:[{fullTestPath:'JFA.GPU.Check',state:'NotRun'}]}]) assert.throws(()=>validateAutomation(r,['JFA.GPU']));
 const good={tests:[{fullTestPath:'JFA.CPU.Check',state:'Success'}]};
 assert.equal(validateAutomation(good,['JFA.CPU']),1);assert.throws(()=>validateAutomation(good,['JFA.GPU']));
});
test('reject WIP conflicts, cycles, unknown and incomplete dependencies, unproved completion',async()=>{
 const cases=[[feature('feat-0','in-progress'),feature('feat-1','in-progress')],[feature('feat-0','not-started',['feat-1']),feature('feat-1','not-started',['feat-0'])],[feature('feat-0','not-started',['feat-9'])],[feature('feat-0'),feature('feat-1','in-progress',['feat-0'])],[feature('feat-0','done')]];
 for(const features of cases) await assert.rejects(validateState({schemaVersion:1,features},'.'));
 assert.equal(await validateState({schemaVersion:1,features:[feature('feat-0','in-progress')]},'.'),1);
});
test('evidence paths cannot escape and stale product evidence fails',async()=>{
 assert.throws(()=>inside('.', '../outside')); assert.throws(()=>inside('.',path.resolve('outside')));
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'jfa-harness-'));
 try {
  await assert.rejects(sourceFingerprint(dir));
  await fs.mkdir(path.join(dir,'Source'));await fs.writeFile(path.join(dir,'Source','test.cpp'),'a');
  const fingerprint=await sourceFingerprint(dir);
  await fs.writeFile(path.join(dir,'Source','test.cpp'),'b');
  assert.notEqual(await sourceFingerprint(dir),fingerprint);
  await assert.rejects(validateAcceptance({engineVersion:'5.8.2',sourceFingerprint:fingerprint},dir),/stale/);
 }finally{await fs.rm(dir,{recursive:true,force:true});}
});
