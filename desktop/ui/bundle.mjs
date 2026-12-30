// SPDX-License-Identifier: MPL-2.0
// Puts src/, the fonts and the engine into one page: build/dusk-and-dawn-ui.html
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath, pathToFileURL } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), root = path.join(here, '../..');
const read = f => fs.readFileSync(path.join(here, f), 'utf8'), b64 = f => fs.readFileSync(f).toString('base64');
const face = (name, weight, file) => `@font-face{font-family:'${name}';font-weight:${weight};src:url(data:font/woff2;base64,${b64(path.join(here, 'fonts', file))}) format('woff2')}`;
export function bundle(extra = '') {
  const page = read('src/index.html')
    .replace('/*@fonts@*/', () => face('Jersey 20', 400, 'jersey-20-latin-400-normal.woff2') + face('Alegreya Sans', 400, 'alegreya-sans-latin-400-normal.woff2') + face('Alegreya Sans', 700, 'alegreya-sans-latin-700-normal.woff2'))
    .replace('/*@wasm@*/', () => b64(path.join(root, 'build/dd_ui.wasm')))
    .replace(/\/\*@file:([\w.]+)@\*\//g, (_, f) => read('src/' + f))
    .replace('</body>', () => extra + '</body>');
  const out = path.join(root, 'build/dusk-and-dawn-ui.html'); fs.writeFileSync(out, page); return out;
}
if (import.meta.url === pathToFileURL(process.argv[1]).href) { const f = bundle(); console.log(path.relative(root, f), Math.round(fs.statSync(f).size / 1024) + ' KB'); }
