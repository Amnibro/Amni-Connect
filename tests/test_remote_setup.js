const fs = require('fs');
const os = require('os');
const path = require('path');
const http = require('http');
const crypto = require('crypto');
const { spawn } = require('child_process');
const io = require('socket.io-client');
const root = path.join(__dirname, '..');
const read = (f) => fs.readFileSync(path.join(root, f), 'utf8');
const mainJs = read('main.js'), indexHtml = read('index.html'), viewerHtml = read('viewer.html'), preloadJs = read('preload.js');
let fail = 0;
const ok = (name, cond) => { console.log((cond ? 'ok' : 'FAIL') + ' ' + name); cond || fail++; };
ok('main aligns APPDATA to appData for Linux/macOS', /!process\.env\.APPDATA && \(process\.env\.APPDATA = app\.getPath\('appData'\)\)/.test(mainJs));
ok('main detects Tailscale 100.64/10 interfaces', /const isTailscaleIp =/.test(mainJs) && /ipcMain\.handle\('get-network-info'/.test(mainJs));
ok('main exposes save-tunnel, clear-tunnel, save-remote-turn, open-external', /ipcMain\.handle\('save-tunnel'/.test(mainJs) && /ipcMain\.handle\('clear-tunnel'/.test(mainJs) && /ipcMain\.handle\('save-remote-turn'/.test(mainJs) && /ipcMain\.handle\('open-external'/.test(mainJs));
ok('open-external enforces https only', mainJs.includes("if (!/^https:\\/\\//i.test(u)) return { ok: false };"));
ok('preload exposes remote setup APIs', /getNetworkInfo/.test(preloadJs) && /saveTunnel/.test(preloadJs) && /clearTunnel/.test(preloadJs) && /saveRemoteTurn/.test(preloadJs) && /openExternal/.test(preloadJs));
ok('host window has Off-LAN Setup modal with Tailscale, Tunnel, and Port Forward tabs', /id="remoteModal"/.test(indexHtml) && /rsPaneTailscale/.test(indexHtml) && /rsPaneTunnel/.test(indexHtml) && /rsPaneForward/.test(indexHtml));
ok('host window Join mode accepts remote host address and parses full invite links', /id="joinHostInput"/.test(indexHtml) && /function applyPastedJoinUrl/.test(indexHtml) && /initSocket\(origin\)/.test(indexHtml));
ok('host window has no default third-party cloud relay URL', !/connect\.amni-scient\.com/.test(indexHtml) && !/connect\.amni-scient\.com/.test(mainJs));
ok('viewer origin parser handles explicit https:// and http:// host values', (() => {
  const m = viewerHtml.match(/const proto = location\.protocol[\s\S]*?const origin = [^\n]*\n/);
  if (!m) return false;
  const resolve = new Function('location', 'host', m[0] + '\nreturn origin;');
  return resolve({ protocol: 'http:', port: '3389' }, 'https://rd.example.com/viewer?code=ABCD') === 'https://rd.example.com:443'
    && resolve({ protocol: 'https:', port: '' }, 'http://100.77.1.5:3389/viewer') === 'http://100.77.1.5:3389';
})());
ok('docs/REMOTE_SETUP.md and README cover Tailscale, Cloudflare Tunnel, Port Forward, and TURN', (() => {
  const doc = read('docs/REMOTE_SETUP.md'), readme = read('README.md');
  return /Tailscale/.test(doc) && /Cloudflare Tunnel/.test(doc) && /3389/.test(doc) && /TURN/.test(doc) && /docs\/REMOTE_SETUP\.md/.test(readme);
})());
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'amni-remote-'));
const cfgDir = path.join(tmp, 'amni-connect');
fs.mkdirSync(cfgDir, { recursive: true });
const HOST = 'rd.selfhosted.example', TURN_URL = 'turn:turn.selfhosted.example:3478', TURN_SECRET = 's'.repeat(48);
fs.writeFileSync(path.join(cfgDir, 'tunnel.json'), JSON.stringify({ hostname: HOST, token: 'tok', requirePasskey: true }));
fs.writeFileSync(path.join(cfgDir, 'remote.json'), JSON.stringify({ turnUrl: TURN_URL, turnSecret: TURN_SECRET }));
const PORT = 33997;
const child = spawn(process.execPath, [path.join(root, 'server.js')], { env: { ...process.env, PORT: String(PORT), APPDATA: tmp, AMNI_CHAT_TURN_URL: '', AMNI_CHAT_TURN_SECRET: '' }, stdio: ['ignore', 'pipe', 'pipe'] });
const req = (method, p, headers = {}) => new Promise((resolve, reject) => {
  const r = http.request({ host: '127.0.0.1', port: PORT, path: p, method, headers }, (res) => { let b = ''; res.on('data', d => b += d); res.on('end', () => { let j = null; try { j = JSON.parse(b); } catch (_) {} resolve({ status: res.statusCode, json: j, body: b }); }); });
  r.on('error', reject); r.end();
});
const wait = (ms) => new Promise(r => setTimeout(r, ms));
(async () => {
  let up = false;
  for (let i = 0; i < 40 && !up; i++) { await wait(200); try { up = (await req('GET', '/health')).status === 200; } catch (_) {} }
  ok('remote-setup test server up', up);
  const st = (await req('GET', '/auth/status', { Host: HOST })).json;
  ok('tunnel.json requirePasskey:true enables remote passkey gate', !!st && st.enabled === true && st.remote === true && st.required === true);
  ok('remote /ice-servers blocked with 401 when requirePasskey:true', (await req('GET', '/ice-servers', { Host: HOST })).status === 401);
  const ice = (await req('GET', '/ice-servers')).json;
  const turn = ice && ice.iceServers && ice.iceServers.find(s => (s.urls || []).includes(TURN_URL));
  ok('server loads TURN from remote.json dynamically', !!ice && ice.turn === true && !!turn && turn.credential === crypto.createHmac('sha1', TURN_SECRET).update(turn.username).digest('base64'));
  const host = io(`http://127.0.0.1:${PORT}`, { transports: ['websocket'] });
  await new Promise(r => { host.on('connect', () => host.emit('create-room', 'SELFHOST1')); host.on('room-created', r); });
  const remoteRes = await new Promise((resolve) => {
    const s = io(`http://127.0.0.1:${PORT}`, { transports: ['websocket'], extraHeaders: { Host: HOST } });
    const t = setTimeout(() => { s.close(); resolve('timeout'); }, 3000);
    s.on('connect', () => s.emit('join-room', 'SELFHOST1'));
    s.on('auth-required', () => { clearTimeout(t); s.close(); resolve('auth-required'); });
    s.on('room-joined', () => { clearTimeout(t); s.close(); resolve('joined'); });
  });
  ok('remote viewer gated by passkey when tunnel.json requirePasskey:true', remoteRes === 'auth-required');
  const lanRes = await new Promise((resolve) => {
    const s = io(`http://127.0.0.1:${PORT}`, { transports: ['websocket'] });
    const t = setTimeout(() => { s.close(); resolve('timeout'); }, 3000);
    s.on('connect', () => s.emit('join-room', 'SELFHOST1'));
    s.on('room-joined', () => { clearTimeout(t); s.close(); resolve('joined'); });
  });
  ok('LAN/local viewer still joins without passkey', lanRes === 'joined');
  fs.unlinkSync(path.join(cfgDir, 'remote.json'));
  const iceCleared = (await req('GET', '/ice-servers')).json;
  ok('clearing remote.json immediately reverts to STUN only', !!iceCleared && iceCleared.turn === false);
  host.close(); child.kill();
  fs.rmSync(tmp, { recursive: true, force: true });
  console.log(fail ? `${fail} FAILED` : 'all ok');
  process.exit(fail ? 1 : 0);
})();
