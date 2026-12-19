// SPDX-License-Identifier: MPL-2.0
// ALL NIGHTER's kit, tested in Chromium with Strudel's own engine (@strudel/web), a fake FM-1 on Web MIDI:
//   sh allnighter/tests/kit/run.sh          (latency.html: the direct path against Strudel's scheduler; func.html: the rest)
const { chromium } = require('playwright');
const page = process.argv[2] || 'func.html', port = process.argv[3] || '8765';
(async () => {
  const b = await chromium.launch({ args: ['--autoplay-policy=no-user-gesture-required'] });
  const p = await b.newPage();
  p.on('pageerror', e => console.log('pageerror', e.message));
  await p.goto(`http://127.0.0.1:${port}/${page}`);
  const r = await p.evaluate(() => window.run());
  const stat = a => { const v = a.filter(x => x != null).sort((x, y) => x - y);
    return v.length ? `n=${v.length}/${a.length} min ${v[0]} med ${v[v.length >> 1]} max ${v[v.length - 1]} ms` : 'none'; };
  for (const k of Object.keys(r)) console.log(k, Array.isArray(r[k]) && typeof r[k][0] === 'number' ? stat(r[k]) : JSON.stringify(r[k]));
  await b.close();
})();
