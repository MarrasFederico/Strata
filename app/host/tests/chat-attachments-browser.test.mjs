// Verifies composer attachments stay scoped to each chat across switches and async PDF uploads.
import test from 'node:test';
import assert from 'node:assert/strict';
import { fileURLToPath } from 'node:url';
import { createServer } from 'vite';
import { chromium } from 'playwright-core';

test('chat composer keeps attachments isolated per chat when switching sessions', {skip: !process.env.STRATA_TEST_CHROME && 'set STRATA_TEST_CHROME to run browser test'}, async t => {
  const server = await createServer({root: fileURLToPath(new URL('..', import.meta.url)), server: {host: '127.0.0.1', port: 0}, logLevel: 'error'});
  await server.listen();
  t.after(() => server.close());
  const browser = await chromium.launch({executablePath: process.env.STRATA_TEST_CHROME, headless: true});
  t.after(() => browser.close());
  const page = await browser.newPage();

  page.setDefaultTimeout(7500);
  const release = Promise.withResolvers();
  t.after(() => release.resolve());
  await page.route('**/api/**', async route => {
    const url = new URL(route.request().url());
    if (url.pathname === '/api/native') return route.fulfill({json: {available: false, instances: [], jobs: [], catalog: {families: []}}});
    if (url.pathname === '/api/chat/upload') {
      await release.promise;
      return route.fulfill({json: {files: [{name: url.searchParams.get('name'), attached: true}]}});
    }
    return route.fulfill({json: {}});
  });
  await page.goto(`http://127.0.0.1:${server.httpServer.address().port}/tests/fixtures/chat-attachments.html`);

  const newChat = page.getByRole('button', {name: 'New test chat'});
  const activeId = page.locator('#active-session');
  const fileInput = page.locator('input[type=file]').first();
  const chips = page.locator('.composer-att__btn');
  const file = (name, mimeType, text) => ({name, mimeType, buffer: Buffer.from(text)});
  const switchTo = async id => {
    await page.locator(`button[data-session-id="${id}"]`).click();
    assert.equal(await activeId.textContent(), id);
  };

  await newChat.click();
  const chatA = await activeId.textContent();
  await fileInput.setInputFiles(file('alpha.txt', 'text/plain', 'alpha content'));
  await chips.getByText('alpha.txt').waitFor();

  // Finish reading another selection only after a new conversation has opened.
  const upload = page.waitForRequest(r => new URL(r.url()).pathname === '/api/chat/upload');
  await fileInput.setInputFiles([file('doc.pdf', 'application/pdf', '%PDF-1.4'), file('late.txt', 'text/plain', 'late content')]);
  assert.equal(new URL((await upload).url()).searchParams.get('sessionId'), chatA);
  await newChat.click();
  const chatB = await activeId.textContent();
  assert.notEqual(chatB, chatA);
  release.resolve();
  await page.locator('button.composer-add:enabled').waitFor();
  assert.deepEqual(await chips.allTextContents(), []);

  await fileInput.setInputFiles(file('beta.txt', 'text/plain', 'beta content'));
  await chips.getByText('beta.txt').waitFor();
  await switchTo(chatA);
  assert.deepEqual(await chips.allTextContents(), ['alpha.txt', 'doc.pdf', 'late.txt']);
  const alpha = page.locator('.composer-att').filter({has: page.getByText('alpha.txt', {exact: true})});
  await alpha.locator('button.st-btn--icon').click();
  await switchTo(chatB);
  assert.deepEqual(await chips.allTextContents(), ['beta.txt']);
  await switchTo(chatA);
  assert.deepEqual(await chips.allTextContents(), ['doc.pdf', 'late.txt']);
});
