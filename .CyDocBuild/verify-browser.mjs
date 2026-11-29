// Headless file:// checks, using the installed browser without desktop automation.
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { mkdir, mkdtemp, readFile, writeFile, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const root = fileURLToPath(new URL('../', import.meta.url));
const output = resolve(root, 'build/cydoc-review');
await mkdir(output, { recursive: true });
const profile = await mkdtemp(resolve(tmpdir(), 'cyhub-doc-'));
const browser = spawn(process.env.CYDOC_BROWSER || 'C:/Program Files/Google/Chrome/Application/chrome.exe', [
    '--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`,
    '--no-first-run', '--no-default-browser-check', '--disable-background-networking',
    '--disable-component-update', '--disable-sync', '--disable-extensions', 'about:blank'
], { windowsHide: true, stdio: ['ignore', 'ignore', 'pipe'] });
let browserError;
browser.on('error', error => { browserError = error; });
browser.stderr.resume();
const pause = ms => new Promise(done => setTimeout(done, ms));
const waitFor = async (check, label) => {
    const until = Date.now() + 15000;
    while (Date.now() < until) {
        if (browserError) throw browserError;
        if (await check()) return;
        await pause(80);
    }
    throw new Error(`Timed out: ${label}`);
};
let socket;
const checks = [], errors = [], requests = [];
try {
    let port;
    await waitFor(async () => {
        try { port = Number((await readFile(resolve(profile, 'DevToolsActivePort'), 'utf8')).split('\n')[0]); return port > 0; }
        catch (error) { if (error.code === 'ENOENT') return false; throw error; }
    }, 'headless browser startup');
    const targets = await (await fetch(`http://127.0.0.1:${port}/json/list`)).json();
    socket = new WebSocket(targets.find(target => target.type === 'page').webSocketDebuggerUrl);
    await new Promise((done, reject) => { socket.addEventListener('open', done, { once: true }); socket.addEventListener('error', reject, { once: true }); });
    let serial = 0;
    const pending = new Map();
    socket.addEventListener('message', event => {
        const message = JSON.parse(event.data);
        if (message.id) {
            const call = pending.get(message.id);
            if (!call) return;
            pending.delete(message.id);
            clearTimeout(call.timer);
            message.error ? call.reject(new Error(message.error.message)) : call.done(message.result);
        }
        if (message.method === 'Runtime.exceptionThrown') errors.push(message.params.exceptionDetails);
        if (message.method === 'Network.loadingFailed') errors.push(message.params);
        if (message.method === 'Network.requestWillBeSent') requests.push(message.params.request.url);
    });
    const send = (method, params = {}) => new Promise((done, reject) => {
        const id = ++serial;
        const timer = setTimeout(() => { pending.delete(id); reject(new Error(`CDP timeout: ${method}`)); }, 15000);
        pending.set(id, { done, reject, timer });
        socket.send(JSON.stringify({ id, method, params }));
    });
    const evaluate = async expression => {
        const result = await send('Runtime.evaluate', { expression, awaitPromise: true, returnByValue: true });
        if (result.exceptionDetails) throw new Error(JSON.stringify(result.exceptionDetails));
        return result.result.value;
    };
    const check = (value, label) => { assert(value, label); checks.push(label); };
    const key = async (name, modifiers = 0) => {
        const keys = { Escape: [27, 'Escape'], k: [75, 'KeyK'], '+': [187, 'Equal'] };
        const [windowsVirtualKeyCode, code] = keys[name];
        await send('Input.dispatchKeyEvent', { type: 'keyDown', key: name, code, windowsVirtualKeyCode, modifiers });
        await send('Input.dispatchKeyEvent', { type: 'keyUp', key: name, code, windowsVirtualKeyCode, modifiers });
    };
    const screenshot = async name => {
        const result = await send('Page.captureScreenshot', { format: 'png', captureBeyondViewport: false });
        await writeFile(resolve(output, name + '.png'), Buffer.from(result.data, 'base64'));
    };
    const base = pathToFileURL(resolve(root, 'Documentation/Documentation.html')).href;
    const navigate = async route => {
        await send('Page.navigate', { url: base + route });
        const locale = route.split('/')[1];
        await waitFor(() => evaluate(`!!document.querySelector('article.prose') && document.documentElement.lang === ${JSON.stringify(locale)} && location.hash === ${JSON.stringify(route)}`), route);
        await evaluate(`new Promise(done => requestAnimationFrame(() => requestAnimationFrame(done)))`);
    };
    await send('Page.enable');
    await send('Runtime.enable');
    await send('Network.enable');
    await send('Network.setBlockedURLs', { urls: ['http://*', 'https://*'] });
    await send('Emulation.setDeviceMetricsOverride', { width: 1440, height: 1000, deviceScaleFactor: 1, mobile: false });
    const manifest = JSON.parse(await readFile(resolve(root, 'Documentation/DocData/manifest.json'), 'utf8'));
    for (const page of manifest.pages) {
        await navigate(`#/${page.locale}/${page.id}`);
        check(await evaluate(`document.querySelector('.article-title h1')?.textContent === ${JSON.stringify(page.title)}`), `${page.locale}/${page.id} renders`);
        check(await evaluate(`document.documentElement.scrollWidth <= innerWidth + 1`), `${page.locale}/${page.id} desktop width`);
    }
    console.log('All 14 page editions rendered through file:// with HTTP/HTTPS blocked.');
    await navigate('#/en/installation/upgrade');
    check(await evaluate(`!!document.getElementById('upgrade')`), 'Existing help anchor');
    await evaluate(`{const select=document.querySelector('.locale-control select');select.value='fr';select.dispatchEvent(new Event('change',{bubbles:true}));}`);
    await waitFor(() => evaluate(`location.hash === '#/fr/installation/upgrade' && document.documentElement.lang === 'fr'`), 'language switch');
    checks.push('Language switch preserves page and anchor');
    await navigate('#/fr/overview');
    await evaluate(`document.querySelector('.pagination-next').click()`);
    await waitFor(() => evaluate(`location.hash === '#/fr/quickstart' && document.querySelector('.article-title h1')?.textContent === 'Trouver ton premier projet'`), 'learning path');
    checks.push('Reading path opens the French tutorial');
    await key('k', 2);
    await waitFor(() => evaluate(`!!document.querySelector('dialog[open] .search-form input')`), 'Ctrl+K search');
    await evaluate(`{const input=document.querySelector('.search-form input');input.value='jeton';input.dispatchEvent(new Event('input',{bubbles:true}));}`);
    await waitFor(() => evaluate(`document.querySelectorAll('#search-results a').length > 0`), 'French search');
    check(await evaluate(`!!document.querySelector('#search-results a[href*="/fr/mcp/"]') || !!document.querySelector('#search-results a[href*="/fr/troubleshooting/"]')`), 'Search returns French section destinations');
    await key('Escape');
    await navigate('#/en/overview?media=catalog');
    await waitFor(() => evaluate(`!!document.querySelector('.cy-image img')?.complete && document.querySelector('.cy-image img')?.naturalWidth > 0`), 'image module');
    await evaluate(`document.querySelector('[data-action="expand"]').click()`);
    check(await evaluate(`!!document.querySelector('.media-expanded') && !document.fullscreenElement`), 'Image enlarges inside reader');
    await key('Escape');
    check(await evaluate(`!document.querySelector('.media-expanded')`), 'Escape reduces image');
    await evaluate(`window.scrollTo(0,0)`);
    await screenshot('overview-en-desktop');
    await navigate('#/fr/updates?media=project-workflow');
    await waitFor(() => evaluate(`!!document.querySelector('.graph-text-view')`), 'graph module');
    await evaluate(`document.querySelector('.graph-text-view').open=true`);
    await waitFor(() => evaluate(`document.querySelectorAll('.graph-node-list>li').length === 4`), 'graph text view');
    await evaluate(`{const input=document.querySelector('[data-graph-search]');input.value='bibliotheque copie';input.dispatchEvent(new Event('input',{bubbles:true}));}`);
    check(await evaluate(`document.querySelectorAll('.graph-node-list>li').length === 1`), 'Graph text search ignores French accents');
    await evaluate(`document.querySelector('[data-locate-node="git"]').click()`);
    check(await evaluate(`document.querySelector('[data-node="git"]').getAttribute('aria-pressed') === 'true'`), 'Graph text view locates a node');
    await evaluate(`document.querySelector('[data-graph="explore"]').click()`);
    await key('+');
    await key('Escape');
    check(await evaluate(`!document.querySelector('.cy-graph').classList.contains('is-exploring')`), 'Escape leaves graph exploration');
    await evaluate(`document.querySelector('.graph-text-view').open=false`);
    await evaluate(`document.querySelector('[data-graph="fit"]').click()`);
    await screenshot('workflow-fr-desktop');
    await navigate('#/en/mcp/connections');
    await evaluate(`document.querySelector('.diagram-expand').click()`);
    check(await evaluate(`!!document.querySelector('.diagram-dialog[open] svg') && !document.fullscreenElement`), 'Diagram enlarges inside reader');
    await key('Escape');
    await waitFor(() => evaluate(`!document.querySelector('.diagram-dialog[open]') && document.activeElement.classList.contains('diagram-expand')`), 'diagram focus restoration');
    check(await evaluate(`!document.querySelector('.diagram-dialog[open]') && document.activeElement.classList.contains('diagram-expand')`), 'Diagram Escape restores focus');
    await evaluate(`document.getElementById('connections').scrollIntoView({behavior:'instant',block:'start'})`);
    await evaluate(`new Promise(done => requestAnimationFrame(done))`);
    await screenshot('mcp-en-diagram');
    await send('Emulation.setDeviceMetricsOverride', { width: 390, height: 844, deviceScaleFactor: 1, mobile: true });
    for (const page of manifest.pages) {
        await navigate(`#/${page.locale}/${page.id}`);
        check(await evaluate(`document.documentElement.scrollWidth <= innerWidth + 1`), `${page.locale}/${page.id} narrow width`);
    }
    await navigate('#/fr/quickstart');
    await screenshot('quickstart-fr-narrow');
    await evaluate(`document.querySelector('[data-menu]').click()`);
    check(await evaluate(`document.querySelector('[data-menu]').getAttribute('aria-expanded') === 'true'`), 'Narrow navigation opens');
    await key('Escape');
    await evaluate(`document.querySelector('[data-set-theme="light"]').click()`);
    check(await evaluate(`document.querySelector('#app').dataset.theme === 'light'`), 'Light theme applied');
    check(requests.filter(url => !/^(file:|data:)/.test(url)).length === 0, 'No remote reader requests');
    check(errors.length === 0, `No browser errors: ${JSON.stringify(errors)}`);
    await writeFile(resolve(output, 'browser-report.json'), JSON.stringify({ base, checks, requests, errors }, null, 2));
    console.log(`Passed ${checks.length} browser checks. Screenshots and report: ${output}`);
} finally {
    socket?.close();
    browser.kill();
    await new Promise(done => { if (browser.exitCode !== null) done(); else { browser.once('exit', done); setTimeout(done, 3000); } });
    await rm(profile, { recursive: true, force: true, maxRetries: 5, retryDelay: 150 }).catch(() => {});
}
