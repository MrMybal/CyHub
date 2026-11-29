import assert from 'node:assert/strict';
import { readFile, stat } from 'node:fs/promises';
import { resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { runInNewContext } from 'node:vm';

const root = fileURLToPath(new URL('../', import.meta.url));
const docs = resolve(root, 'Documentation');
const read = path => readFile(path, 'utf8');
const json = async path => JSON.parse(await read(path));
const manifest = await json(resolve(docs, 'DocData/manifest.json'));
const config = await json(resolve(root, '.CyDocBuild/cydoc.config.json'));
const pages = new Map(manifest.pages.map(page => [`${page.locale}/${page.id}`, page]));
const ids = page => [...page.html.matchAll(/\bid="([^"]+)"/g)].map(match => match[1]);
const decode = value => value.replaceAll('&quot;', '"').replaceAll('&#39;', "'").replaceAll('&lt;', '<').replaceAll('&gt;', '>').replaceAll('&amp;', '&');
const media = page => [...page.html.matchAll(/data-config="([^"]+)"/g)].map(match => JSON.parse(decode(match[1])));
const shape = item => ({ id: item.id, nodes: item.nodes?.map(node => ({ id: node.id, inputs: node.inputs?.map(port => port.id), outputs: node.outputs?.map(port => port.id) })), links: item.links });
const exists = async path => assert((await stat(path)).isFile(), `Missing export file: ${path}`);
function route(href) {
    const match = decode(href).split('?')[0].match(/^#\/([^/]+)\/([^/]+)(?:\/(.+))?$/);
    if (!match) return;
    const page = pages.get(`${decodeURIComponent(match[1])}/${decodeURIComponent(match[2])}`);
    assert(page, `Missing route: ${href}`);
    if (match[3]) assert(ids(page).includes(decodeURIComponent(match[3])), `Missing anchor: ${href}`);
}

assert.equal(manifest.defaultLocale, 'en');
assert.deepEqual(manifest.locales.map(item => item.code), ['en', 'fr']);
assert.equal(manifest.logo, 'assets/cyhub.png');
assert.equal(pages.size, manifest.pages.length, 'Duplicate page/locale');
for (const english of manifest.pages.filter(page => page.locale === 'en')) {
    const french = pages.get(`fr/${english.id}`);
    assert(french?.text.trim(), `Missing French content: ${english.id}`);
    assert.equal(String(french.sourceRevision), String(english.revision), `Stale translation: ${english.id}`);
    assert.deepEqual(french.headings.map(h => h.id), english.headings.map(h => h.id));
    assert.deepEqual(media(french).map(shape), media(english).map(shape));
    for (const key of ['parent', 'previous', 'next', 'kind']) assert.equal(french[key], english[key], `${key} mismatch: ${english.id}`);
    assert.notEqual(french.text, english.text, `Untranslated body: ${english.id}`);
}
assert.equal(manifest.pages.length, 2 * manifest.pages.filter(page => page.locale === 'en').length);
for (const page of manifest.pages) {
    assert(!['ai', 'internal'].includes(page.audience));
    assert(!/DocAI|CYDOC_SOURCE_DIR|translation-report\.json/.test(page.text), 'Internal instructions in human content');
    assert.equal(page.kind, 'guide', `Illustrated guide incorrectly classified: ${page.id}`);
    for (const link of page.links || []) route(link);
    for (const asset of page.assets || []) await exists(resolve(docs, 'DocData', asset));
    for (const field of ['previous', 'next']) if (page[field]) {
        const [id, anchor] = page[field].split('#');
        route(`#/${page.locale}/${id}${anchor ? '/' + anchor : ''}`);
    }
    if (page.parent) assert(pages.has(`${page.locale}/${page.parent}`));
}
const baselineFlag = process.argv.indexOf('--baseline');
if (baselineFlag !== -1) {
    const baseline = await json(resolve(process.argv[baselineFlag + 1]));
    for (const old of baseline.pages) {
        const current = pages.get(`${old.locale}/${old.id}`);
        assert(current, `Removed page: ${old.locale}/${old.id}`);
        for (const id of ids(old)) assert(ids(current).includes(id), `Removed anchor: ${old.id}#${id}`);
        for (const item of media(old)) assert(media(current).some(now => now.id === item.id), `Removed media: ${old.id}/${item.id}`);
    }
    console.log(`Preserved ${baseline.pages.length} original page editions, all compiled anchors and media IDs.`);
}
const report = await json(resolve(docs, 'DocData/translation-report.json'));
for (const key of ['missing', 'outdated', 'untracked']) assert.deepEqual(report[key], []);
const bootstrap = {};
runInNewContext(await read(resolve(docs, 'DocData/data.js')), bootstrap, { timeout: 1000 });
assert.deepEqual(JSON.parse(JSON.stringify(bootstrap.CYDOC_DATA)), manifest);
assert.deepEqual(Array.from(bootstrap.CYDOC_OPTIONS.modules), ['image', 'graph']);
for (const name of config.modules) await exists(resolve(docs, `DocData/media-${name}.js`));
await exists(resolve(docs, 'DocData/CyDoc-MIT.txt'));
const version = await json(resolve(docs, 'DocData/cydoc-version.json'));
assert.equal(version.version, '0.2.0');
assert.equal(version.commit, '9837f815cdaa67e3206f68e15d04f4700f040dbf');
assert.equal(await read(resolve(docs, 'DocAI.md')), await read(resolve(root, '.CyDocBuild/DocAI.md')));
for (const filename of ['README.md', 'README.fr.md']) {
    const markdown = await read(resolve(root, filename));
    for (const link of markdown.matchAll(/Documentation\/Documentation\.html(#[^\s)"<>]+)/g)) route(link[1]);
    for (const link of markdown.matchAll(/(?:\]\(|(?:href|src)=")([^\s)"<>]+)[)"]/g)) {
        if (/^(?:https?:|#)/.test(link[1])) continue;
        await stat(resolve(root, link[1].split('#')[0]));
    }
}
const entry = await read(resolve(docs, 'Documentation.html'));
assert(entry.includes('<html lang="en">') && entry.includes('<title>CyHub — Documentation</title>'));
assert(!entry.includes('type="module"'), 'Offline bootstrap must use classic scripts');
for (const resource of entry.matchAll(/(?:src|href)="([^"]+)"/g)) {
    assert(!/^(?:https?:)?\/\//.test(resource[1]), 'Remote runtime resource');
    await exists(resolve(docs, resource[1]));
}
for (const locale of ['en', 'fr']) route(`#/${locale}/overview`);
const dashboard = await read(resolve(root, 'src/dashboard.cpp'));
assert(dashboard.includes('file_url(manual) + "#/" + cyui::locale() + "/overview"'));
const cmake = await read(resolve(root, 'CMakeLists.txt'));
assert(cmake.includes('install(DIRECTORY Documentation/ DESTINATION Documentation'));
console.log(`Verified ${manifest.pages.length} page editions, translations, reading paths, local assets, README links and help/package destinations.`);
console.log(`Offline entry: ${resolve(docs, 'Documentation.html')}`);
