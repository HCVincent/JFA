import fs from 'node:fs/promises';
import { createReadStream, createWriteStream } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createHash, randomUUID } from 'node:crypto';
import { spawn } from 'node:child_process';

export const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
export const exists = async (p) => fs.access(p).then(() => true, () => false);
export const readJson = async (p) => JSON.parse((await fs.readFile(p, 'utf8')).replace(/^\uFEFF/, ''));
export function inside(base, relative) {
  if (typeof relative !== 'string' || !relative || path.isAbsolute(relative)) throw new Error('Expected nonempty relative repository path: ' + relative);
  const resolved = path.resolve(base, relative);
  const rel = path.relative(base, resolved);
  if (!rel || rel === '..' || rel.startsWith('..' + path.sep) || path.isAbsolute(rel)) throw new Error('Path escapes repository: ' + relative);
  return resolved;
}
export async function artifact(base, relative) {
  const resolved = inside(base, relative);
  const realBase = await fs.realpath(base);
  const real = await fs.realpath(resolved);
  inside(realBase, path.relative(realBase, real));
  const stat = await fs.stat(real);
  if (!stat.isFile() || stat.size === 0) throw new Error('Evidence must be a nonempty file: ' + relative);
  return real;
}
export async function validateState(state, base) {
  if (state.schemaVersion !== 1 || !Array.isArray(state.features) || state.features.length === 0) throw new Error('Feature schemaVersion=1 and nonempty features required');
  const map = new Map();
  const statuses = ['not-started', 'in-progress', 'blocked', 'done'];
  for (const f of state.features) {
    if (!/^feat-\d+$/.test(f.id) || map.has(f.id)) throw new Error('Invalid/duplicate feature ID: ' + f.id);
    if (!f.name || !f.description || !statuses.includes(f.status)) throw new Error('Missing behavior or invalid status: ' + f.id);
    if (!Array.isArray(f.dependencies) || new Set(f.dependencies).size !== f.dependencies.length) throw new Error('Invalid dependencies: ' + f.id);
    if (!f.verification?.command || !Array.isArray(f.verification.acceptance) || !f.verification.acceptance.length) throw new Error('Missing executable verification/acceptance: ' + f.id);
    if (!Array.isArray(f.requiredEvidence) || !f.requiredEvidence.length || !Array.isArray(f.evidence)) throw new Error('Missing evidence contract: ' + f.id);
    map.set(f.id, f);
  }
  if (state.features.filter(f => f.status === 'in-progress').length > 1) throw new Error('WIP=1 violated: finish or explicitly block the active feature first');
  const visiting = new Set(), visited = new Set();
  function visit(id) {
    if (visiting.has(id)) throw new Error('Dependency cycle at ' + id);
    if (visited.has(id)) return;
    visiting.add(id);
    for (const dep of map.get(id).dependencies) {
      if (!map.has(dep)) throw new Error('Unknown dependency ' + dep);
      visit(dep);
    }
    visiting.delete(id); visited.add(id);
  }
  for (const f of state.features) {
    visit(f.id);
    if (['in-progress', 'done'].includes(f.status) && f.dependencies.some(id => map.get(id).status !== 'done')) throw new Error('Unfinished dependency for ' + f.id);
    for (const e of f.evidence) {
      if (!e.kind || !e.summary) throw new Error('Evidence needs kind/path/summary: ' + f.id);
      await artifact(base, e.path);
    }
    if (f.status === 'done') {
      for (const kind of f.requiredEvidence) if (!f.evidence.some(e => e.kind === kind)) throw new Error('Cannot mark ' + f.id + ' done without ' + kind + ' evidence');
    }
  }
  return state.features.length;
}
export function validateAutomation(report, requiredGroups) {
  const tests = [];
  function walk(value) {
    if (!value || typeof value !== 'object') return;
    if (typeof value.fullTestPath === 'string' && value.fullTestPath.startsWith('JFA.')) tests.push(value);
    for (const child of Object.values(value)) if (typeof child === 'object') {
      if (Array.isArray(child)) child.forEach(walk); else walk(child);
    }
  }
  walk(report);
  if (!tests.length) throw new Error('Automation report contains zero JFA tests; implement/register tests, do not treat exit 0 as pass');
  for (const group of requiredGroups) if (!tests.some(t => t.fullTestPath.startsWith(group))) throw new Error('Missing required test group: ' + group);
  const failed = tests.filter(t => t.state !== 'Success');
  if (failed.length || Number(report.failed || 0) > 0 || Number(report.notRun || 0) > 0 || Number(report.inProcess || 0) > 0) throw new Error('Failed/incomplete Automation tests: ' + failed.map(t => t.fullTestPath + '=' + t.state).join(', '));
  return tests.length;
}
export async function sourceFingerprint(base = root) {
  const hash = createHash('sha256'); let count = 0;
  const ignored = new Set(['Binaries', 'Intermediate', 'Saved', 'DerivedDataCache', '.git', '.harness']);
  async function walk(dir) {
    for (const item of (await fs.readdir(dir, {withFileTypes:true})).sort((a,b) => a.name.localeCompare(b.name))) {
      if (ignored.has(item.name)) continue;
      const full = path.join(dir, item.name);
      if (item.isSymbolicLink()) throw new Error('Product fingerprint does not follow symlinks: ' + full);
      if (item.isDirectory()) await walk(full);
      else if (item.isFile()) {
        hash.update(path.relative(base, full).replaceAll('\\', '/') + '\0');
        for await (const chunk of createReadStream(full)) hash.update(chunk);
        hash.update('\0'); count++;
      }
    }
  }
  for (const dir of ['Source', 'Plugins', 'Shaders', 'Config', 'Content', 'Build']) if (await exists(path.join(base, dir))) await walk(path.join(base, dir));
  for (const name of (await fs.readdir(base)).filter(n => n.endsWith('.uproject')).sort()) { hash.update(name + '\0'); hash.update(await fs.readFile(path.join(base,name))); count++; }
  if (!count) throw new Error('No product source/assets yet; create feat-001 before generating product evidence');
  return hash.digest('hex');
}
export async function validateAcceptance(manifest, base = root) {
  if (!/^5\.8(?:\.|$)/.test(manifest.engineVersion || '')) throw new Error('Acceptance must record UE 5.8.x');
  if (manifest.sourceFingerprint !== await sourceFingerprint(base)) throw new Error('Visual/GPU evidence is stale or missing: rerun against current product, then record --fingerprint');
  for (const name of ['growth', 'retreat', 'obstacle']) {
    const scenario = manifest.scenarios?.[name];
    if (scenario?.status !== 'passed' || typeof scenario.steps !== 'string' || !scenario.steps.trim() || !scenario.artifacts?.length) throw new Error('Missing executed scenario: ' + name);
    for (const file of scenario.artifacts) {
      if (!/\.(png|jpe?g|webp|mp4|webm)$/i.test(file)) throw new Error('Scenario needs actual visual artifact: ' + file);
      await artifact(base, file);
    }
  }
  for (const key of ['visualReview', 'gpuValidation', 'performance', 'reopenVerification']) await artifact(base, manifest[key]);
}
export async function config() {
  const shared = await readJson(path.join(root, 'harness.config.json'));
  const local = await exists(path.join(root, '.harness/local.json')) ? await readJson(path.join(root, '.harness/local.json')) : {};
  const engineRoot = process.env.UE_ROOT || local.engineRoot;
  if (!engineRoot) throw new Error('Set UE_ROOT or .harness/local.json engineRoot; see docs/ENVIRONMENT.md');
  return {...shared, ...local, engineRoot};
}
export async function runLogged(label, executable, args, options = {}) {
  const directory = path.join(root, '.harness/runs', new Date().toISOString().replaceAll(':','-').replaceAll('.','-') + '-' + label + '-' + randomUUID().slice(0,8));
  await fs.mkdir(directory, {recursive:true});
  const logPath = path.join(directory, 'output.log');
  const output = createWriteStream(logPath);
  const startedAt = new Date().toISOString();
  const result = await new Promise((resolve) => {
    const child = spawn(executable, args, {cwd:options.cwd || root, windowsHide:true, shell:false, env:{...process.env, ...options.env}});
    let timedOut = false, spawnError = null;
    const timer = setTimeout(() => { timedOut = true; child.kill(); }, options.timeoutMs || 1200000);
    child.stdout?.on('data', b => { output.write(b); process.stdout.write(b); });
    child.stderr?.on('data', b => { output.write(b); process.stderr.write(b); });
    child.on('error', e => { spawnError = e.message; });
    child.on('close', (code,signal) => { clearTimeout(timer); resolve({exitCode:code ?? 1, signal, timedOut, spawnError, pid:child.pid}); });
  });
  await new Promise(resolve => output.end(resolve));
  const record = {label, executable, args, cwd:options.cwd || root, startedAt, finishedAt:new Date().toISOString(), ...result, logPath};
  await fs.writeFile(path.join(directory,'result.json'), JSON.stringify(record,null,2));
  console.log('Run evidence: ' + directory);
  if (result.exitCode !== 0 || result.timedOut || result.spawnError) throw new Error(label + ' failed: ' + JSON.stringify(result) + '; see ' + logPath);
  return {directory,logPath};
}
