import test from 'node:test';
import assert from 'node:assert/strict';
import {resolve} from 'node:path';
import {createRequire} from 'node:module';
import {build} from 'esbuild';

const root=resolve(import.meta.dirname,'..');
const virtual={'./ui':"export const Icon=()=>null;",'./FloatingMenu':"export const FloatingMenu=()=>null;"};
const stubs={name:'stubs',setup(b){b.onResolve({filter:/^\.\/(ui|FloatingMenu)$/},a=>({path:a.path,namespace:'stub'}));b.onLoad({filter:/.*/,namespace:'stub'},a=>({contents:virtual[a.path],loader:'js'}));}};
const out=await build({stdin:{contents:"export {setTranslationLanguage} from './src/lib/i18n'; export {VersionPicker} from './src/components/VersionPicker'; export {PcFitCard} from './src/components/PcFitCard';",resolveDir:root},bundle:true,write:false,platform:'node',format:'cjs',jsx:'automatic',plugins:[stubs],external:['react','react-dom','react/jsx-runtime'],loader:{'.json':'json'}});
const require=createRequire(resolve(root,'package.json'));
const mod={exports:{}};new Function('module','exports','require',out.outputFiles[0].text)(mod,mod.exports,require);
const {renderToStaticMarkup}=require('react-dom/server');
const React=require('react');
const {VersionPicker, PcFitCard} = mod.exports;
const render = (component, props) => renderToStaticMarkup(React.createElement(component, props));
const version = { id: 'test', sourceFamily: 'qwen4-35b-a3b', model: 'GSQ-RCO-IQ3_XXS', fit_gb: 37.3, download_gb: 38.2 };
const picker = (v, details) => render(VersionPicker, {
  versions: [v], selectedId: v.id, hardware: { ram_gb: 31.9, vram_gb: 15.9 }, details,
});

test('both picker modes label the combined files without claiming full residency', () => {
  for (const details of [true, false]) {
    assert.match(picker(version, details), /Model \+ PLE · 37\.3 GB/);
  }
  assert.match(picker({ ...version, custom: true }, true), /37\.3 GB RAM \+ VRAM/);
  assert.match(picker({ ...version, model: 'Compact' }, true), /37\.3 GB RAM \+ VRAM/);
});

test('the disk-backed table replaces only the pre-load RAM estimate', () => {
  const pc = { gpuName: 'RX 9060 XT', ramGb: 31.9, vramGb: 15.9, fit: { known: true, vramUseGb: 16, ramUseGb: 22, spillGb: 0 } };
  const html = render(PcFitCard, { ...pc, pleOnDisk: true });
  assert.match(html, /PLE.*on disk/);
  assert.doesNotMatch(html, /22 GB of RAM/);
  assert.match(render(PcFitCard, pc), /22 GB of RAM/);
  assert.doesNotMatch(render(PcFitCard, { ...pc, pleOnDisk: true, loaded: [pc] }), /PLE/);
});

test('the Korean picker and computer card both explain the PLE figure', async () => {
  await mod.exports.setTranslationLanguage('ko');
  try {
    assert.match(picker(version, true), /모델 \+ PLE · 37\.3 GB/);
    const fit = { known: true, vramUseGb: 16, ramUseGb: 22 };
    assert.match(render(PcFitCard, { vramGb: 15.9, ramGb: 31.9, fit, pleOnDisk: true }), /디스크의 PLE 파일/);
  } finally {
    await mod.exports.setTranslationLanguage('en');
  }
});
