// Run with STRATA_TEST_CHROME set to the browser executable. Some webviews lack a JPEG XL decoder.
import test from 'node:test';
import assert from 'node:assert/strict';
import { fileURLToPath } from 'node:url';
import { createServer } from 'vite';
import { chromium } from 'playwright-core';

test('a JPEG XL drop becomes a supported picture or reports an unsupported format', {skip: !process.env.STRATA_TEST_CHROME}, async t => {
  const server = await createServer({root: fileURLToPath(new URL('..', import.meta.url)), server:{host:'127.0.0.1', port:0, strictPort:false}, logLevel:'error'});
  t.after(() => server.close());
  await server.listen();
  const browser = await chromium.launch({executablePath:process.env.STRATA_TEST_CHROME, headless:true});
  t.after(() => browser.close());
  const page = await browser.newPage();
  page.setDefaultTimeout(5000);
  await page.route('**/api/native', route => route.fulfill({json:{available:true,defaultId:'vision',instances:[{id:'vision',status:'ready',vision:true,model:'test',label:'Test',gpus:[]}],jobs:[],catalog:{families:[]}}}));
  const ready = page.waitForResponse(r => r.url().endsWith('/api/native'));
  await page.goto(`http://127.0.0.1:${server.httpServer.address().port}/tests/fixtures/picture-feedback.html`);
  await ready;
  await page.waitForSelector('input[type=file]', {state:'attached'});
  // 8x8 red square encoded with libjxl, lossless.
  const data = '/wpBQCQIBAEAPABLGIsVgF3U/wAiMFOqiT4=';
  const supported = await page.evaluate(async data => {
    const file = new File([Uint8Array.from(atob(data), c => c.charCodeAt(0))], 'red.JXL');
    const {pendingChatPhotos, photoBlob} = await import('/src/lib/chat-photos.ts');
    window.queued = () => pendingChatPhotos('test');
    window.readPhoto = photoBlob;
    window.dispatchEvent(new CustomEvent('strata:drop-files', {detail:[file]}));
    try { (await createImageBitmap(file)).close(); return true; }
    catch { return false; }
  }, data);
  await page.waitForFunction(() => window.queued().length || document.querySelector('#notice').textContent);
  if (supported) {
    const result = await page.evaluate(async () => {
      const [photo] = window.queued();
      if (!photo) return null;
      const blob = await window.readPhoto(photo);
      const bitmap = await createImageBitmap(blob);
      const info = [photo.name, blob.type, bitmap.width, bitmap.height];
      bitmap.close();
      return info;
    });
    assert.deepEqual(result, ['red.png','image/png',8,8]);
    await page.locator('input[type=file]').first().setInputFiles({name:'second.jxl',mimeType:'image/jxl',buffer:Buffer.from(data,'base64')});
    await page.waitForFunction(() => window.queued().length === 2);
    assert.equal(await page.evaluate(() => window.queued()[1].name), 'second.png');
  } else {
    assert.match(await page.locator('#notice').textContent(), /PNG, JPEG or WebP/);
    assert.equal(await page.evaluate(() => window.queued().length), 0);
    return;
  }
  await page.locator('input[type=file]').first().setInputFiles({name:'invalid.jxl',mimeType:'image/jxl',buffer:Buffer.from('bad')});
  await page.waitForFunction(() => document.querySelector('#notice').textContent.includes('PNG, JPEG or WebP'));
  assert.equal(await page.evaluate(() => window.queued().length), 2);
});
