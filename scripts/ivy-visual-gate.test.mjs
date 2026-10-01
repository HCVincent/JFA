import {test} from 'node:test';
import assert from 'node:assert/strict';
import {ivyVisualDecision} from './lib/ivy-visual-gate.mjs';
const shots=[{path:'whole.png',sha256:'whole-v1'},{path:'side.png',sha256:'side-v1'}];
const approved={sourceFingerprint:'product-v1',status:'approved',reviewer:'explicit-review',reviewedAt:'2026-10-01',conclusion:'Whole plant and side reviewed',artifacts:shots};
test('technical archive cannot self-approve; rejection survives',()=>{
 assert.equal(ivyVisualDecision(null,'product-v1',shots).passed,false);
 assert.equal(ivyVisualDecision({...approved,status:'rejected',reason:'Leaf strings'},'product-v1',shots).status,'rejected');
});
test('source changes, new views and replaced images require a new review',()=>{
 assert.equal(ivyVisualDecision(approved,'product-v2',shots).passed,false);
 assert.equal(ivyVisualDecision(approved,'product-v1',[...shots,{path:'macro.png',sha256:'new'}]).passed,false);
 assert.equal(ivyVisualDecision(approved,'product-v1',[{path:'whole.png',sha256:'replacement'}]).passed,false);
 assert.equal(ivyVisualDecision(approved,'product-v1',[shots[0]]).passed,false);
 assert.equal(ivyVisualDecision({...approved,conclusion:''},'product-v1',shots).passed,false);
 assert.equal(ivyVisualDecision(approved,'product-v1',shots).passed,true);
});
