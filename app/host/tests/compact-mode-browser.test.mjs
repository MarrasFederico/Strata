// Run with STRATA_TEST_CHROME set to a Chromium executable.
import test from 'node:test';
import assert from 'node:assert/strict';
import { once } from 'node:events';
import { createServer } from 'node:http';
import { fileURLToPath } from 'node:url';
import { createServer as createViteServer } from 'vite';
import { chromium } from 'playwright-core';

test('Chat only hides /compact and switching to an agent mode restores it', {skip: !process.env.STRATA_TEST_CHROME && 'set STRATA_TEST_CHROME to run browser test'}, async t => {
  const vite = await createViteServer({
    root: fileURLToPath(new URL('..', import.meta.url)),
    server: {middlewareMode: true, hmr: false, ws: false, proxy: {}},
    logLevel: 'error',
  });
  t.after(() => vite.close());
  const server = createServer(vite.middlewares).listen(0, '127.0.0.1');
  t.after(() => { server.close(); server.closeAllConnections(); });
  await once(server, 'listening');
  const browser = await chromium.launch({executablePath: process.env.STRATA_TEST_CHROME, headless: true});
  t.after(() => browser.close());
  const page = await browser.newPage();
  page.setDefaultTimeout(7500);
  const instance = {id: 'local', label: 'Local', status: 'ready', gpus: []};
  await page.route('**/api/**', route => {
    const path = new URL(route.request().url()).pathname;
    if (path === '/api/native') return route.fulfill({json: {available: true, defaultId: instance.id, instances: [instance], jobs: [], catalog: {families: []}}});
    return route.fulfill({json: {}});
  });
  await page.goto(`http://127.0.0.1:${server.address().port}/tests/fixtures/compact-mode.html`);
  const input = page.getByRole('textbox', {name: 'Message Strata'});
  const mode = page.getByRole('button', {name: /^Mode: /});
  for (const label of ['Chat only', 'Ask first', 'Read only', 'Auto', 'Chat only']) {
    await mode.click();
    await page.getByRole('menuitemradio').filter({hasText: label}).click();
    await page.getByRole('button', {name: 'Mode: ' + label, exact: true}).waitFor();
    await input.fill('/');
    await page.getByRole('option', {name: /^\/loop/}).waitFor();
    assert.equal(await page.getByRole('option', {name: /^\/compact/}).count(), label === 'Chat only' ? 0 : 1, label);
    await input.press('Escape');
    await input.fill('');
  }
});
