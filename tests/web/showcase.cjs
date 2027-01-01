// showcase.cjs - drives the showcase sample in headless Chromium: waits
// for its main window, opens the View menu and the Settings dialog (a
// modal dialog), types a new title and presses Enter, then checks the
// page's title, which the web backend takes from the main window.
//
//   node tests/web/showcase.cjs <page directory> <screenshot directory>
//
// The page directory holds index.html, index.js, index.wasm and, when
// there is one, the font package (fonts.js, fonts.data). A small server
// gives them with the two headers that threads need.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
'use strict';
const fs = require('fs');
const http = require('http');
const path = require('path');
const { chromium } = require('playwright');

const [pageDir, shotDir] = process.argv.slice(2);
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm',
                '.data': 'application/octet-stream' };

// Serves the files of pageDir with the headers for cross-origin isolation.
function serve() {
  const server = http.createServer((req, res) => {
    const name = path.basename(new URL(req.url, 'http://x').pathname) || 'index.html';
    const file = path.join(pageDir, name);
    if (!fs.existsSync(file)) {
      res.writeHead(404);
      res.end();
      return;
    }
    res.writeHead(200, { 'Content-Type': TYPES[path.extname(name)] || 'application/octet-stream',
                         'Cross-Origin-Opener-Policy': 'same-origin',
                         'Cross-Origin-Embedder-Policy': 'require-corp' });
    fs.createReadStream(file).pipe(res);
  });
  return new Promise(resolve => server.listen(0, '127.0.0.1', () => resolve(server)));
}

// Waits until the page's title is want; fails after ms milliseconds.
async function waitTitle(page, want, ms) {
  await page.waitForFunction(t => document.title === t, want, { timeout: ms });
}

(async () => {
  const server = await serve();
  const url = `http://127.0.0.1:${server.address().port}/index.html`;
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1024, height: 768 } });
  const errors = [];
  let fontsLoaded = false;
  page.on('pageerror', e => errors.push(e.message));
  page.on('console', m => { if (m.type() === 'error') errors.push(m.text()); else console.log(`console: ${m.text()}`); });
  page.on('response', r => { if (r.url().endsWith('/fonts.data') && r.ok()) fontsLoaded = true; });
  const shot = name => page.screenshot({ path: path.join(shotDir, name + '.png') });
  let ok = false;
  try {
    const start = Date.now();
    await page.goto(url);
    // The sample names its main window "Showcase"; the window is at
    // (120, 90) on the screen, so its menu bar is at y = 122.
    await waitTitle(page, 'Showcase', 60000);
    console.log(`main window after ${(Date.now() - start) / 1000} s`);
    await page.waitForTimeout(500);
    await shot('1-main');
    await page.mouse.click(178, 122);  // View
    await page.waitForTimeout(500);
    await shot('2-menu');
    await page.mouse.click(212, 187);  // Settings...
    await page.waitForTimeout(800);
    await shot('3-dialog');
    await page.keyboard.press('Control+A');
    await page.keyboard.type('Hello from the web', { delay: 10 });
    await shot('4-typed');
    await page.keyboard.press('Enter');
    await waitTitle(page, 'Hello from the web', 10000);
    await page.waitForTimeout(300);
    await shot('5-after');
    console.log('the title changed through the modal dialog');
    // The sample keeps the title in the registry, which the page keeps in
    // IndexedDB: after a reload, the main window has it again.
    await page.waitForTimeout(1500);
    await page.reload();
    await waitTitle(page, 'Hello from the web', 60000);
    await page.waitForTimeout(500);
    await shot('6-reloaded');
    console.log('the title stayed after the page loaded again');
    if (fs.existsSync(path.join(pageDir, 'fonts.data')) && !fontsLoaded) throw new Error('fonts.data did not load');
    if (errors.length) throw new Error('errors on the page:\n' + errors.join('\n'));
    ok = true;
  } catch (e) {
    console.log(`FAIL: ${e.message}`);
    for (const m of errors) console.log(`page: ${m}`);
    await shot('failure').catch(() => {});
  }
  await browser.close();
  server.close();
  process.exit(ok ? 0 : 1);
})();
