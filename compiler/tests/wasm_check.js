// Runs the WebAssembly build in Node and checks it gives the same JSON as the native compiler.
const fs = require('fs'), { execFileSync } = require('child_process');
const bytes = fs.readFileSync(__dirname + '/../baiscript.wasm');
const mod = new WebAssembly.Module(bytes);
function compile(src, opt, run) {
  let mem;
  const wasi = new Proxy({}, { get: (_, name) => (...a) => {
    if (name === 'fd_write') { // count bytes so stdio does not loop
      const v = new DataView(mem.buffer); let n = 0;
      for (let i = 0; i < a[2]; i++) n += v.getUint32(a[1] + i * 8 + 4, true);
      v.setUint32(a[3], n, true); return 0;
    }
    if (name === 'proc_exit') throw new Error('exit ' + a[0]);
    return 0; } });
  const inst = new WebAssembly.Instance(mod, { wasi_snapshot_preview1: wasi });
  mem = inst.exports.memory; inst.exports._initialize();
  const enc = new TextEncoder().encode(src + '\0');
  const p = inst.exports.malloc(enc.length);
  new Uint8Array(mem.buffer, p, enc.length).set(enc);
  const r = inst.exports.bai_compile(p, opt, run);
  const len = inst.exports.bai_strlen(r);
  return new TextDecoder().decode(new Uint8Array(mem.buffer, r, len));
}
let bad = 0;
for (const f of process.argv.slice(2)) {
  for (const opt of [1, 0]) {
    const w = compile(fs.readFileSync(f, 'utf8'), opt, 1);
    const n = execFileSync(__dirname + '/../baic', ['--json', opt ? '-O1' : '-O0', f], { maxBuffer: 1 << 28 }).toString().trim();
    const same = w === n;
    if (!same) bad++;
    console.log((same ? 'OK   ' : 'FAIL ') + f + ' -O' + opt);
  }
}
process.exit(bad ? 1 : 0);
