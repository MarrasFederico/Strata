import assert from 'node:assert/strict';
import { mkdir, mkdtemp, rm, symlink, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import test from 'node:test';
import { detectDrmGpus } from '../server/device-probes.mjs';

const GIB = 1024 ** 3;
/** A /sys with these cards, listed in DRM card order; `kfd` names their addresses in the order of the KFD nodes. */
async function fakeSys(cards, kfd) {
  const sys = await mkdtemp(join(tmpdir(), 'strata-sys-'));
  const put = async (path, text) => { await mkdir(join(path, '..'), { recursive: true }); await writeFile(path, text); };
  await mkdir(join(sys, 'class/drm'), { recursive: true });
  for (const [n, card] of cards.entries()) {
    const device = join(sys, 'devices', card.bus);
    await put(join(device, 'vendor'), `${card.vendor}\n`);
    if (card.vram) await put(join(device, 'mem_info_vram_total'), `${card.vram}\n`);
    for (const name of [`card${n}`, `renderD${128 + n}`]) {
      await mkdir(join(sys, 'class/drm', name));
      await symlink(device, join(sys, 'class/drm', name, 'device'));
    }
  }
  const node = (n, text) => put(join(sys, 'class/kfd/kfd/topology/nodes', String(n), 'properties'), text);
  if (kfd) await node(0, 'cpu_cores_count 16\nsimd_count 0\ngfx_target_version 0\ndrm_render_minor 0\n');
  for (const [n, bus] of (kfd ?? []).entries()) {
    await node(n + 1, `simd_count 4\ngfx_target_version 110000\ndrm_render_minor ${128 + cards.findIndex(c => c.bus === bus)}\n`);
  }
  return sys;
}
async function detected(cards, kfd) {
  const sys = await fakeSys(cards, kfd);
  try { return (await detectDrmGpus({ sys, run: async () => '' })).map(g => [g.index, g.busId]); }
  finally { await rm(sys, { recursive: true, force: true }); }
}

const igpu = { bus: '0000:13:00.0', vendor: '0x1002', vram: 2 * GIB };
const xtx = { bus: '0000:03:00.0', vendor: '0x1002', vram: 24 * GIB };
const intel = { bus: '0000:00:02.0', vendor: '0x8086' };
const linux = { skip: process.platform === 'win32' && 'the addresses are not valid file names on Windows' };

test('#12443: AMD cards are numbered as the engine numbers them, not in DRM card order', linux, async () => {
  assert.deepEqual(await detected([igpu, xtx], [xtx.bus, igpu.bus]), [[0, xtx.bus], [1, igpu.bus]]);
});

test('#12443: a card of another make keeps its place, and so does an AMD card the engine cannot use', linux, async () => {
  assert.deepEqual(await detected([intel, igpu, xtx], [xtx.bus, igpu.bus]), [[0, intel.bus], [1, xtx.bus], [2, igpu.bus]]);
  assert.deepEqual(await detected([igpu, xtx], [xtx.bus]), [[0, xtx.bus], [1, igpu.bus]]);
});

test('without a KFD topology the cards stay as they were listed', linux, async () => {
  assert.deepEqual((await detected([xtx], null)), [[0, xtx.bus]]);
  assert.equal((await detected([igpu, xtx], null)).length, 2);
});
