// SPDX-License-Identifier: MPL-2.0
// node desktop/ui/dev.mjs  ->  http://localhost:5178, reloads itself whenever a file in src/ changes
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url'; import { bundle } from './bundle.mjs';
const src = path.join(path.dirname(fileURLToPath(import.meta.url)), 'src'), live = new Set();
fs.watch(src, () => { for (const r of live) r.write('data: go\n\n'); });
http.createServer((q, r) => {
  if (q.url === '/live') { r.writeHead(200, { 'content-type': 'text/event-stream' }); live.add(r); q.on('close', () => live.delete(r)); return; }
  try { const f = bundle('<script>new EventSource("/live").onmessage=()=>location.reload()</script>'); r.writeHead(200, { 'content-type': 'text/html', 'cache-control': 'no-store' }); r.end(fs.readFileSync(f)); }
  catch (e) { r.writeHead(500); r.end(String(e)); }
}).listen(5178, '127.0.0.1', () => console.log('http://localhost:5178'));
