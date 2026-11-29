import { spawnSync } from 'node:child_process';
import { copyFile, readFile, stat, writeFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const workspace = fileURLToPath(new URL('.', import.meta.url));
const command = process.argv[2] ?? 'build';
const source = process.env.CYDOC_SOURCE_DIR;
if (!['build', 'check'].includes(command) || !source) {
    console.error('Set CYDOC_SOURCE_DIR to a prepared CyDoc 0.2.0 installation (9837f81). Run build.mjs [build|check].');
    process.exit(1);
}

const packageInfo = JSON.parse(await readFile(resolve(source, 'package.json'), 'utf8'));
const revision = '9837f815cdaa67e3206f68e15d04f4700f040dbf';
if (packageInfo.name !== 'cydoc' || packageInfo.version !== '0.2.0') {
    throw new Error('This manual requires CyDoc 0.2.0 from MrMybal/CyDoc, revision 9837f81.');
}
if (await stat(resolve(source, '.git')).then(() => true, error => {
    if (error.code === 'ENOENT') return false;
    throw error;
})) {
    const head = spawnSync('git', ['-C', resolve(source), '-c', `safe.directory=${resolve(source).replaceAll('\\', '/')}`, 'rev-parse', 'HEAD'], { encoding: 'utf8' });
    if (head.status !== 0 || head.stdout.trim() !== revision)
        throw new Error(`Prepare the CyDoc checkout at ${revision} before building this manual.`);
}

const result = spawnSync(process.execPath, [
    resolve(source, 'tools/cli.mjs'), command, resolve(workspace, 'cydoc.config.json')
], { cwd: workspace, stdio: 'inherit' });
if (result.error)
    throw result.error;
if (result.status !== 0)
    process.exit(result.status ?? 1);

const docs = resolve(workspace, '../Documentation');
// Brand the generated entry at build time; keep the upstream offline bootstrap intact.
const entry = resolve(docs, 'Documentation.html');
await writeFile(entry, (await readFile(entry, 'utf8'))
    .replace('<html lang="fr">', '<html lang="en">')
    .replace(/<meta name="description" content="[^"]*">/, '<meta name="description" content="CyHub — project catalog, installations, updates and MCP guides. / Catalogue, installations, mises à jour et guides MCP.">')
    .replace(/<link rel="icon"[^>]*>/, '<link rel="icon" href="DocData/assets/cyhub.png" type="image/png">')
    .replace('<title>CyDoc — Documentation</title>', '<title>CyHub — Documentation</title>')
    .replace(/<noscript>.*?<\/noscript>/, '<noscript>Enable JavaScript to read the CyHub manual. / Activez JavaScript pour lire le manuel CyHub.</noscript>'));
await copyFile(resolve(workspace, 'DocAI.md'), resolve(docs, 'DocAI.md'));
await copyFile(resolve(source, 'LICENSE'), resolve(docs, 'DocData/CyDoc-MIT.txt'));
await writeFile(resolve(docs, 'DocData/cydoc-version.json'), JSON.stringify({
    name: 'cydoc', version: packageInfo.version,
    repository: 'https://github.com/MrMybal/CyDoc',
    commit: revision
}, null, 2) + '\n');
