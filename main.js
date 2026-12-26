const { app, BrowserWindow, ipcMain, desktopCapturer, clipboard, Tray, Menu, nativeImage, screen, shell, systemPreferences } = require('electron');
const path = require('path');
const fs = require('fs');
const { spawn } = require('child_process');
const net = require('net');
const os = require('os');
!process.env.APPDATA && (process.env.APPDATA = app.getPath('appData'));
const USER_DATA = path.join(app.getPath('appData'), 'amni-connect');
const CACHE_DIR = path.join(USER_DATA, 'Cache');
const GPU_CACHE_DIR = path.join(USER_DATA, 'GPUCache');
try { fs.mkdirSync(CACHE_DIR, { recursive: true }); } catch (_) {}
try { fs.mkdirSync(GPU_CACHE_DIR, { recursive: true }); } catch (_) {}
app.setPath('userData', USER_DATA);
app.setPath('cache', CACHE_DIR);
app.commandLine.appendSwitch('disk-cache-dir', CACHE_DIR);
app.commandLine.appendSwitch('gpu-disk-cache-dir', GPU_CACHE_DIR);
app.commandLine.appendSwitch('disable-gpu-shader-disk-cache');
app.commandLine.appendSwitch('disable-features', process.platform === 'win32' ? 'CalculateNativeWinOcclusion,WebRtcHideLocalIpsWithMdns' : 'WebRtcHideLocalIpsWithMdns');
app.commandLine.appendSwitch('force-fieldtrials', 'WebRTC-HideLocalIpsWithMdns/Disabled/');
app.commandLine.appendSwitch('disable-renderer-backgrounding');
app.commandLine.appendSwitch('disable-background-timer-throttling');
app.commandLine.appendSwitch('disable-backgrounding-occluded-windows');
if (process.platform === 'linux') {
  app.commandLine.appendSwitch('enable-features', 'WebRTCPipeWireCapturer,UseOzonePlatform');
  app.commandLine.appendSwitch('ozone-platform-hint', 'auto');
}
// The NSIS one-click installer moves the previous install to %TEMP%\...\old-install and
// launches THAT copy. It then takes the single-instance lock, so every later click on the
// taskbar/Start shortcut just re-shows the stale window and you keep running the old build.
// Bounce out of any copy that is not the installed one before the lock is taken.
function installedExe() {
  const base = process.env['ProgramFiles'] || 'C:\\Program Files';
  return path.join(base, 'Amni-Connect', 'amni-connect.exe');
}
if (process.platform === 'win32' && app.isPackaged && /\\Temp\\|\\old-install\\/i.test(process.execPath)) {
  const real = installedExe();
  if (fs.existsSync(real) && real.toLowerCase() !== process.execPath.toLowerCase()) {
    try { spawn(real, [], { detached: true, stdio: 'ignore', windowsHide: false }).unref(); } catch (_) {}
    app.quit();
    process.exit(0);
  }
}
const gotSingleLock = app.requestSingleInstanceLock();
if (!gotSingleLock) {
  app.quit();
  process.exit(0);
}
let mainWindow, rustProcess, rustClient;
let signalingServer;
let reconnectTimer = null;
let videoClient = null;
let videoBuf = Buffer.alloc(0);
let helloWait = null;
let hwPending = false;
let hwPendingAt = 0;
let hwWanted = false;
let hwDead = false;
let lastDegraded = '';
let rustReady = false;
let tray = null;
let trayHost = false;
let trayOccupancy = 0;
let quitting = false;
const RUST_PORT = 7878;
const VIDEO_PORT = 7879;
const HW_MAGIC = 0x31434E41;
const RUST_NAME = process.platform === 'win32' ? 'amni-control.exe' : 'amni-control';
function rustBinPath() {
  const packed = path.join(process.resourcesPath || '', RUST_NAME);
  if (packed && fs.existsSync(packed)) return packed;
  return path.join(__dirname, 'rust', 'target', 'release', RUST_NAME);
}
const RUST_LOG = path.join(USER_DATA, 'amni-control.log');
const HOST_LOG = path.join(USER_DATA, 'host.log');
function hostLog(msg) {
  try { fs.appendFileSync(HOST_LOG, `[${new Date().toISOString()}] ${msg}\n`); } catch (_) {}
}
app.on('second-instance', () => showWindow());
app.on('before-quit', () => { quitting = true; hostLog('before-quit'); stopTunnel(); stopQuickTunnel(); });
app.on('child-process-gone', (_e, d) => hostLog(`child-process-gone type=${d && d.type} reason=${d && d.reason} exit=${d && d.exitCode}`));
app.on('render-process-gone', (_e, _wc, d) => hostLog(`render-process-gone reason=${d && d.reason} exit=${d && d.exitCode}`));
process.on('uncaughtException', (e) => hostLog('uncaughtException ' + ((e && e.stack) || e)));

function trayIcon() {
  const p = [path.join(__dirname, 'ui', 'brand', 'tray.png'), path.join(__dirname, 'assets', 'icon.png')].find((f) => fs.existsSync(f));
  try { if (p) return process.platform === 'darwin' ? nativeImage.createFromPath(p).resize({ height: 18 }) : nativeImage.createFromPath(p); } catch (_) {}
  return nativeImage.createEmpty();
}
function rebuildTrayMenu(label) {
  if (!tray) return;
  tray.setToolTip(label || 'Amni-Connect');
  const items = [
    { label: label || 'Amni-Connect', enabled: false },
    { type: 'separator' },
    { label: 'Show', click: () => showWindow() }
  ];
  if (trayOccupancy > 0) {
    items.push({ label: trayOccupancy === 1 ? 'Boot viewer' : 'Boot ' + trayOccupancy + ' viewers', click: () => mainWindow?.webContents.send('tray-boot-viewer') });
  }
  if (trayHost) items.push({ label: 'End session', click: () => mainWindow?.webContents.send('tray-end-session') });
  items.push({ type: 'separator' }, { label: 'Quit', click: () => { quitting = true; trayHost = false; app.quit(); } });
  tray.setContextMenu(Menu.buildFromTemplate(items));
}
function ensureTray(label) {
  if (!tray) {
    try {
      const icon = trayIcon();
      if (!icon || icon.isEmpty()) return false;
      tray = new Tray(icon);
      tray.on('click', () => showWindow());
    } catch (e) {
      console.error('[amni-connect] tray failed', e);
      trayHost = false;
      return false;
    }
  }
  rebuildTrayMenu(label);
  return true;
}
function showWindow() {
  if (!mainWindow) createWindow();
  const wc = mainWindow.webContents;
  const url = (wc && wc.getURL()) || '';
  if (wc.isCrashed() || !/index\.html/i.test(url)) {
    hostLog('window reload url=' + url + ' crashed=' + wc.isCrashed());
    wc.loadFile('index.html');
  } else {
    try { wc.invalidate(); } catch (_) {}
  }
  mainWindow.setSkipTaskbar(false);
  if (mainWindow.isMinimized()) mainWindow.restore();
  mainWindow.show();
  mainWindow.focus();
}
function hideWindow() {
  if (!mainWindow) return;
  try { mainWindow.webContents.setBackgroundThrottling(false); } catch (_) {}
  mainWindow.setSkipTaskbar(true);
  mainWindow.hide();
}
function teardownSession() {
  stopTunnel();
  stopQuickTunnel();
  rustWrite({ type: 'capture-stop' });
  rustClient?.destroy();
  videoClient?.destroy();
  rustProcess?.kill();
  killStrayRust();
  signalingServer?.close?.();
}

function ensureRustExecutable() {
  if (process.platform === 'win32') return;
  try { fs.chmodSync(rustBinPath(), 0o755); } catch (_) {}
}

let lastSpawnAttempt = 0;
let lastRestart = 0;
let lastPong = 0;
let pingTimer = null;
const SPAWN_COOLDOWN_MS = 5000;
const RESTART_COOLDOWN_MS = 20000;
const PING_MS = 5000;
const PONG_DEADLINE_MS = 15000;
function hostStatus(msg) {
  mainWindow?.webContents.send('status-update', msg);
}
const ELEVATED_TASK = 'AmniControlElevated';
let elevatedTask = process.platform === 'win32';
let mediumReplaced = false;
function killStrayRust() {
  if (elevatedTask) { try { spawn('schtasks', ['/end', '/tn', ELEVATED_TASK], { stdio: 'ignore' }).on('error', () => {}); } catch (_) {} }
  const [bin, args] = process.platform === 'win32' ? ['taskkill', ['/F', '/IM', 'amni-control.exe']] : ['pkill', ['-x', 'amni-control']];
  try { spawn(bin, args, { stdio: 'ignore' }).on('error', () => {}); } catch (_) {}
}
function restartRust(reason) {
  const now = Date.now();
  if (now - lastRestart < RESTART_COOLDOWN_MS) return;
  lastRestart = now;
  lastPong = now;
  hostStatus(`Input backend unresponsive (${reason}) - restarting amni-control`);
  try { rustProcess?.kill(); } catch (_) {}
  killStrayRust();
  rustProcess = null;
  lastSpawnAttempt = 0;
  setTimeout(() => { trySpawnRust(); connectRustClient(); }, 800);
}
function onRustData(buf) {
  lastPong = Date.now();
  String(buf).split('\n').filter(Boolean).forEach(line => {
    let msg = null;
    try { msg = JSON.parse(line); } catch (_) { return; }
    if (msg.type === 'capture-status') {
      const reason = String(msg.reason || '').trim();
      hwWanted && msg.ok === false && reason && !hwDead && (hwDead = true, hostLog(`hardware capture stopped: ${reason}`), mainWindow?.webContents.send('hw-dead', { reason }));
      msg.ok && (hwDead = false);
      return;
    }
    if (msg.type !== 'pong') return;
    if (msg.elevated === false && elevatedTask && !mediumReplaced) { mediumReplaced = true; hostLog('adopted daemon is medium integrity - restarting through the elevated task'); return restartRust('medium-integrity daemon'); }
    const degraded = msg.errs > 0 || msg.misses > 0 ? `Input backend degraded: errs=${msg.errs} misses=${msg.misses} direct=${msg.direct} ${msg.last || ''}`.trim() : msg.direct ? 'Input backend is driving the cursor directly' : '';
    degraded !== lastDegraded && (lastDegraded = degraded, degraded && hostStatus(degraded));
  });
}
function startPing() {
  if (pingTimer) return;
  pingTimer = setInterval(() => {
    if (!rustClient || rustClient.destroyed) return;
    try { rustClient.write(JSON.stringify({ type: 'ping' }) + '\n'); } catch (_) {}
    hwWanted && rustWrite({ type: 'capture-status' });
    lastPong && Date.now() - lastPong > PONG_DEADLINE_MS && restartRust('no pong');
  }, PING_MS);
}
function spawnRustDirect() {
  try {
    const rustLogFd = fs.openSync(RUST_LOG, 'a');
    rustProcess = spawn(rustBinPath(), [], {
      stdio: ['ignore', rustLogFd, rustLogFd],
      detached: process.platform === 'win32',
      windowsHide: true
    });
    rustProcess.on('error', () => {});
  } catch (_) {}
}
function trySpawnRust() {
  if (rustProcess && rustProcess.exitCode === null) return;
  const now = Date.now();
  if (now - lastSpawnAttempt < SPAWN_COOLDOWN_MS) return;
  lastSpawnAttempt = now;
  ensureRustExecutable();
  if (!elevatedTask) return spawnRustDirect();
  try {
    const t = spawn('schtasks', ['/run', '/tn', ELEVATED_TASK], { stdio: 'ignore' });
    t.on('error', () => { elevatedTask = false; spawnRustDirect(); });
    t.on('exit', (code) => {
      if (code === 0) return hostStatus('Input backend started elevated (UIPI-proof)');
      elevatedTask = false;
      hostStatus('Elevated input task missing - falling back to medium integrity (elevated windows will swallow input)');
      spawnRustDirect();
    });
  } catch (_) { elevatedTask = false; spawnRustDirect(); }
}

function spawnRust() {
  const probe = new net.Socket();
  probe.once('connect', () => { probe.destroy(); connectRustClient(); });
  probe.once('error', () => {
    probe.destroy();
    trySpawnRust();
    setTimeout(connectRustClient, 800);
  });
  probe.connect(RUST_PORT, '127.0.0.1');
}

function scheduleReconnect() {
  if (reconnectTimer) return;
  reconnectTimer = setTimeout(() => { reconnectTimer = null; trySpawnRust(); connectRustClient(); }, 2000);
}

function rustWrite(obj) {
  if (!rustClient || rustClient.destroyed) return false;
  try { rustClient.write(JSON.stringify(obj) + '\n'); return true; } catch (_) { return false; }
}

function onVideoData(chunk) {
  videoBuf = Buffer.concat([videoBuf, chunk]);
  let sentVideo = false;
  while (videoBuf.length >= 16) {
    if (videoBuf.readUInt32LE(0) !== HW_MAGIC) { videoBuf = videoBuf.subarray(1); continue; }
    const len = videoBuf.readUInt32LE(4);
    if (len > 8000000) { videoBuf = videoBuf.subarray(4); continue; }
    if (videoBuf.length < 16 + len) break;
    const kind = videoBuf.readUInt16LE(8);
    const flags = videoBuf.readUInt16LE(10);
    const ts = videoBuf.readUInt32LE(12);
    const payload = Buffer.from(videoBuf.subarray(16, 16 + len));
    videoBuf = videoBuf.subarray(16 + len);
    if (kind === 1 && helloWait) {
      let msg = {};
      try { msg = JSON.parse(payload.toString('utf8')); } catch (_) {}
      const fn = helloWait; helloWait = null; fn({ ok: true, ...msg });
    }
    if (kind === 2 && !(flags & 1) && hwPending && Date.now() - hwPendingAt < 80) continue;
    if (kind === 2) sentVideo = true;
    mainWindow?.webContents.send('hw-video', { kind, flags, ts, payload });
  }
  if (sentVideo) { hwPending = true; hwPendingAt = Date.now(); }
}

function connectVideoClient() {
  if (videoClient && !videoClient.destroyed) return;
  const stale = videoClient;
  stale && (stale.removeAllListeners(), stale.destroy());
  const sock = new net.Socket();
  videoClient = sock;
  videoBuf = Buffer.alloc(0);
  sock.on('data', (chunk) => videoClient === sock && onVideoData(chunk));
  sock.on('error', () => {});
  sock.on('close', () => { videoClient === sock && (videoClient = null); });
  sock.connect(VIDEO_PORT, '127.0.0.1');
}

function connectRustClient() {
  rustClient?.removeAllListeners();
  rustClient?.destroy();
  rustClient = new net.Socket();
  rustClient.on('connect', () => { lastPong = Date.now(); rustReady = true; startPing(); rustWrite({ type: 'ping' }); hostStatus('Rust input backend connected'); connectVideoClient(); });
  rustClient.on('data', onRustData);
  rustClient.on('error', () => {});
  rustClient.on('close', () => { rustReady = false; scheduleReconnect(); });
  rustClient.connect(RUST_PORT, '127.0.0.1');
}

function createWindow() {
  mainWindow = new BrowserWindow({
    width: 1200,
    height: 800,
    backgroundColor: '#0A0B0E',
    show: false,
    // No File/Edit/View bar under the title bar: every other Amni app has just
    // the system title bar. Alt still shows it, and its shortcuts keep working.
    autoHideMenuBar: true,
    webPreferences: {
      preload: path.join(__dirname, 'preload.js'),
      nodeIntegration: false,
      contextIsolation: true,
      enableRemoteModule: false,
      backgroundThrottling: false
    }
  });
  mainWindow.once('ready-to-show', () => { if (mainWindow && !mainWindow.isDestroyed()) mainWindow.show(); });
  mainWindow.loadFile('index.html');
  mainWindow.webContents.on('did-fail-load', (_e, code, desc, url) => {
    hostLog('did-fail-load ' + code + ' ' + desc + ' ' + url);
    setTimeout(() => { if (mainWindow && !mainWindow.isDestroyed()) mainWindow.loadFile('index.html'); }, 400);
  });
  mainWindow.webContents.on('unresponsive', () => {
    hostLog('webContents unresponsive — reloading');
    if (mainWindow && !mainWindow.isDestroyed()) mainWindow.loadFile('index.html');
  });
  mainWindow.webContents.on('render-process-gone', (_e, d) => {
    hostLog(`webContents render-process-gone reason=${d && d.reason} exit=${d && d.exitCode}`);
    if (d && d.reason !== 'clean-exit') {
      setTimeout(() => { if (mainWindow && !mainWindow.isDestroyed()) mainWindow.loadFile('index.html'); }, 300);
    }
  });
  mainWindow.on('close', (e) => {
    if (quitting) return;
    e.preventDefault();
    ensureTray('Amni-Connect') ? (hideWindow(), hostLog('window hidden — signaling still listening')) : (mainWindow.minimize(), hostLog('no tray icon — window minimized to the taskbar instead of hidden'));
  });
  mainWindow.on('minimize', () => {
    if (!ensureTray('Amni-Connect')) return;
    if (mainWindow.isMinimized()) mainWindow.restore();
    hideWindow();
    hostLog('window hidden — minimize, session stays up');
  });
}

function elevatedTaskXml(bin) {
  const esc = (s) => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
  return `<?xml version="1.0" encoding="UTF-16"?>
<Task version="1.2" xmlns="http://schemas.microsoft.com/windows/2004/02/mit/task">
  <RegistrationInfo><Description>Amni-Connect elevated input daemon</Description></RegistrationInfo>
  <Triggers><LogonTrigger><Enabled>true</Enabled></LogonTrigger></Triggers>
  <Principals><Principal id="Author"><LogonType>InteractiveToken</LogonType><RunLevel>HighestAvailable</RunLevel></Principal></Principals>
  <Settings>
    <MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>
    <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>
    <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>
    <AllowHardTerminate>true</AllowHardTerminate>
    <StartWhenAvailable>true</StartWhenAvailable>
    <IdleSettings><StopOnIdleEnd>false</StopOnIdleEnd><RestartOnIdle>false</RestartOnIdle></IdleSettings>
    <AllowStartOnDemand>true</AllowStartOnDemand>
    <Enabled>true</Enabled>
    <ExecutionTimeLimit>PT0S</ExecutionTimeLimit>
    <Priority>5</Priority>
  </Settings>
  <Actions Context="Author"><Exec><Command>${esc(bin)}</Command><WorkingDirectory>${esc(path.dirname(bin))}</WorkingDirectory></Exec></Actions>
</Task>`;
}
function createElevatedTask(bin) {
  const xmlPath = path.join(USER_DATA, 'amni-control-task.xml');
  try {
    fs.mkdirSync(USER_DATA, { recursive: true });
    fs.writeFileSync(xmlPath, Buffer.concat([Buffer.from([0xff, 0xfe]), Buffer.from(elevatedTaskXml(bin), 'utf16le')]));
  } catch (_) { return hostStatus('Elevated input task missing - remote typing into admin windows may fail'); }
  const args = ['/create', '/tn', ELEVATED_TASK, '/xml', xmlPath, '/f'];
  const elevate = path.join(process.resourcesPath || '', 'elevate.exe');
  const done = (ok, via) => {
    elevatedTask = ok === 0;
    hostLog(`elevated task create via ${via} exit=${ok}`);
    hostStatus(ok === 0 ? `Created elevated input task (${via})` : 'Elevated input task missing - remote typing into admin windows may fail');
    ok === 0 && via === 'uac' && restartRust('elevated task registered');
  };
  const viaUac = () => {
    if (!fs.existsSync(elevate)) return done(1, 'none');
    hostStatus('Approve the UAC prompt once so remote input works over admin windows');
    const u = spawn(elevate, ['-wait', 'schtasks', ...args], { stdio: 'ignore', windowsHide: true });
    u.on('error', () => done(1, 'uac'));
    u.on('exit', (ok) => done(ok, 'uac'));
  };
  const c = spawn('schtasks', args, { stdio: 'ignore' });
  c.on('error', viaUac);
  c.on('exit', (ok) => ok === 0 ? done(0, 'schtasks') : viaUac());
}
function ensureElevatedTask() {
  if (process.platform !== 'win32') return;
  const bin = rustBinPath();
  const chunks = [];
  const q = spawn('schtasks', ['/query', '/tn', ELEVATED_TASK, '/xml'], { stdio: ['ignore', 'pipe', 'ignore'] });
  q.stdout.on('data', (d) => chunks.push(d));
  q.on('error', () => createElevatedTask(bin));
  q.on('exit', (code) => {
    const buf = Buffer.concat(chunks);
    const out = buf[0] === 0xff && buf[1] === 0xfe ? buf.toString('utf16le') : buf.toString('utf8');
    const cmd = (out.match(/<Command>([^<]*)<\/Command>/) || [])[1] || '';
    if (code === 0 && cmd.trim().toLowerCase() === bin.toLowerCase()) return;
    createElevatedTask(bin);
  });
}

let tunnelProc = null, tunnelRetry = 0, tunnelState = 'idle', tunnelMsg = '', tunnelTimer = null;
let qtProc = null, qtState = 'idle', qtUrl = '', qtMsg = '';
const TUNNEL_LOG = path.join(USER_DATA, 'tunnel.log');
const QT_LOG = path.join(USER_DATA, 'quick-tunnel.log');
const TUNNEL_FILE = path.join(USER_DATA, 'tunnel.json');
const REMOTE_FILE = path.join(USER_DATA, 'remote.json');
const LINUX_AUTOSTART = path.join(app.getPath('home'), '.config', 'autostart', 'amni-connect.desktop');
const emitNetwork = () => mainWindow?.webContents.send('network-updated', getNetworkInfo());
function startQuickTunnel() {
  if (quitting || (qtProc && qtProc.exitCode === null)) return { ok: !!qtProc, info: getNetworkInfo() };
  const bin = cloudflaredBin();
  if (!bin) { qtState = 'missing-binary'; qtMsg = 'Install cloudflared first'; emitNetwork(); return { ok: false, error: qtMsg, info: getNetworkInfo() }; }
  qtState = 'starting'; qtUrl = ''; qtMsg = 'Creating temporary HTTPS URL…'; emitNetwork();
  const port = Number(process.env.PORT) || 3389;
  const logStream = fs.createWriteStream(QT_LOG, { flags: 'a' });
  try {
    qtProc = spawn(bin, ['tunnel', '--no-autoupdate', '--url', `http://127.0.0.1:${port}`], { stdio: ['ignore', 'pipe', 'pipe'], windowsHide: true });
  } catch (e) { qtState = 'error'; qtMsg = e.message || 'Could not start cloudflared'; logStream.end(); emitNetwork(); return { ok: false, error: qtMsg, info: getNetworkInfo() }; }
  const onOut = (chunk) => {
    const text = String(chunk || '');
    try { logStream.write(text); } catch (_) {}
    const m = text.match(/https:\/\/[a-z0-9-]+\.trycloudflare\.com/i);
    if (m && m[0] !== qtUrl) { qtUrl = m[0].toLowerCase(); qtState = 'connected'; qtMsg = 'Temporary HTTPS URL live'; hostLog('quick-tunnel up ' + qtUrl); hostStatus('Quick Tunnel ready: ' + qtUrl); emitNetwork(); }
  };
  qtProc.stdout.on('data', onOut);
  qtProc.stderr.on('data', onOut);
  qtProc.on('error', (e) => { qtState = 'error'; qtMsg = e.message || 'Quick Tunnel failed'; emitNetwork(); });
  qtProc.on('exit', (code) => { qtProc = null; qtUrl = ''; qtState = 'idle'; qtMsg = code ? `Quick Tunnel exited (${code})` : ''; logStream.end(); !quitting && emitNetwork(); });
  return { ok: true, info: getNetworkInfo() };
}
function stopQuickTunnel() {
  const p = qtProc;
  qtProc = null; qtUrl = ''; qtState = 'idle'; qtMsg = '';
  try { p?.kill(); } catch (_) {}
  process.platform === 'win32' && p?.pid && spawn('taskkill', ['/F', '/PID', String(p.pid)], { stdio: 'ignore' }).on('error', () => {});
  !quitting && mainWindow && emitNetwork();
}
function autostartEnabled() {
  if (process.platform === 'linux') return fs.existsSync(LINUX_AUTOSTART);
  try { return !!app.getLoginItemSettings().openAtLogin; } catch (_) { return false; }
}
function setAutostart(on) {
  if (process.platform === 'linux') {
    try {
      if (!on) { fs.unlinkSync(LINUX_AUTOSTART); return true; }
      const execPath = process.env.APPIMAGE || process.execPath;
      fs.mkdirSync(path.dirname(LINUX_AUTOSTART), { recursive: true });
      fs.writeFileSync(LINUX_AUTOSTART, `[Desktop Entry]\nName=Amni-Connect\nExec="${execPath}"\nTerminal=false\nType=Application\nX-GNOME-Autostart-enabled=true\n`);
      return true;
    } catch (_) { return false; }
  }
  try { app.setLoginItemSettings({ openAtLogin: !!on }); return true; } catch (_) { return false; }
}
function getOsReadiness() {
  const { lanIp, tailscaleIp } = detectAddresses(), cf = !!cloudflaredBin(), port = Number(process.env.PORT) || 3389, host = os.hostname(), mdns = (host.toLowerCase().replace(/[^a-z0-9-]/g, '') || 'amni-host') + '.local';
  const binOk = fs.existsSync(rustBinPath()), checks = [];
  if (process.platform === 'darwin') {
    const scr = (() => { try { return systemPreferences.getMediaAccessStatus('screen'); } catch (_) { return 'unknown'; } })();
    const acc = (() => { try { return systemPreferences.isTrustedAccessibilityClient(false); } catch (_) { return false; } })();
    checks.push({ id: 'mac-screen', label: 'Screen Recording', ok: scr === 'granted', detail: scr === 'granted' ? 'Granted' : `Status: ${scr} — grant to share your screen`, action: scr === 'granted' ? '' : 'mac-screen', actionLabel: 'Open Settings' });
    checks.push({ id: 'mac-access', label: 'Accessibility Input', ok: acc, detail: acc ? 'Granted' : 'Needed so your phone can move mouse and type', action: acc ? '' : 'mac-access', actionLabel: 'Open Settings' });
    checks.push({ id: 'input-bin', label: 'Input helper (amni-control)', ok: binOk, detail: binOk ? 'Bundled and ready' : 'Missing — rebuild macOS package', action: '', actionLabel: '' });
  } else if (process.platform === 'linux') {
    const wayland = PORTAL_CAPTURE;
    const uinputOk = (() => { try { fs.accessSync('/dev/uinput', fs.constants.W_OK); return true; } catch (_) { return false; } })();
    checks.push({ id: 'linux-session', label: wayland ? 'Wayland + PipeWire capture' : 'X11 screen capture', ok: true, detail: wayland ? 'Portal asks which screen to share on first host' : 'Direct screen capture active', action: '', actionLabel: '' });
    checks.push({ id: 'linux-uinput', label: 'Input device (/dev/uinput)', ok: !wayland || uinputOk, detail: uinputOk ? 'Writable — full touch & pointer control ready' : wayland ? 'Not writable — run: sudo usermod -aG input $USER (then re-login)' : 'X11 input via xdo/XTest', action: '', actionLabel: '' });
    checks.push({ id: 'input-bin', label: 'Input helper (amni-control)', ok: binOk, detail: binOk ? 'Bundled and ready' : 'Missing — run install-linux.sh', action: '', actionLabel: '' });
  } else {
    checks.push({ id: 'win-elev', label: 'Elevated input task', ok: elevatedTask, detail: elevatedTask ? 'Registered (works over admin windows)' : 'Not elevated — approve UAC once when prompted', action: '', actionLabel: '' });
    checks.push({ id: 'win-port', label: `Port ${port} firewall & RDP`, ok: port !== 3389, detail: port === 3389 ? 'Port 3389 matches Windows RDP — use Tailscale or Tunnel instead of router forwarding' : `Custom port ${port}`, action: '', actionLabel: '' });
    checks.push({ id: 'input-bin', label: 'Input helper (amni-control.exe)', ok: binOk, detail: binOk ? 'Bundled and ready' : 'Missing from resources', action: '', actionLabel: '' });
  }
  checks.push({ id: 'mdns', label: 'LAN auto-discovery (mDNS)', ok: !!lanIp && lanIp !== 'localhost', detail: `${mdns} (${lanIp}:${port})`, action: '', actionLabel: '' });
  checks.push({ id: 'tailscale', label: 'Tailscale mesh VPN', ok: !!tailscaleIp, detail: tailscaleIp ? `Connected (${tailscaleIp})` : 'Not detected — install for easiest private off-LAN access', action: tailscaleIp ? '' : 'ext-tailscale', actionLabel: 'Get Tailscale' });
  checks.push({ id: 'cloudflared', label: 'Cloudflare Quick / Named Tunnel', ok: cf, detail: cf ? 'cloudflared installed and ready' : 'Not installed — optional for HTTPS browser access', action: cf ? '' : 'ext-cloudflared', actionLabel: 'Get cloudflared' });
  return { platform: process.platform, hostname: host, mdns, autostart: autostartEnabled(), checks, installCmd: process.platform === 'win32' ? 'winget install Cloudflare.cloudflared' : process.platform === 'darwin' ? 'brew install cloudflared' : 'See developers.cloudflare.com/cloudflare-one/connections/connect-networks/downloads/' };
}
const readJsonFile = (p) => { try { return JSON.parse(fs.readFileSync(p, 'utf8')); } catch (_) { return {}; } };
function cloudflaredBin() {
  const exe = process.platform === 'win32' ? 'cloudflared.exe' : 'cloudflared';
  const envDirs = String(process.env.PATH || '').split(path.delimiter).filter(Boolean).map(d => path.join(d, exe));
  const c = [path.join(process.resourcesPath || '', exe), 'C:\\Program Files (x86)\\cloudflared\\cloudflared.exe', 'C:\\Program Files\\cloudflared\\cloudflared.exe', path.join(app.getPath('home'), '.cloudflared', exe), '/opt/homebrew/bin/cloudflared', '/usr/local/bin/cloudflared', '/usr/bin/cloudflared', ...envDirs];
  return c.find(p => { try { return fs.existsSync(p) && fs.statSync(p).isFile(); } catch (_) { return false; } }) || '';
}
function cloudflaredPath() { return cloudflaredBin() || 'cloudflared'; }
function startTunnel() {
  const cfg = readJsonFile(TUNNEL_FILE);
  if (!cfg.token || !cfg.hostname || quitting) { tunnelState = cfg.hostname ? 'configured' : 'idle'; tunnelMsg = cfg.hostname ? 'External proxy/tunnel hostname set' : ''; return; }
  if (tunnelProc && tunnelProc.exitCode === null) return;
  const bin = cloudflaredBin();
  if (!bin) { tunnelState = 'missing-binary'; tunnelMsg = 'cloudflared not installed'; hostLog('tunnel spawn skipped: cloudflared missing'); return hostStatus('Tunnel not started: install cloudflared first'); }
  const fd = fs.openSync(TUNNEL_LOG, 'a');
  try {
    tunnelProc = spawn(bin, ['tunnel', '--no-autoupdate', 'run', '--token', cfg.token], { stdio: ['ignore', fd, fd], windowsHide: true });
  } catch (e) { tunnelState = 'error'; tunnelMsg = e.message; hostLog('tunnel spawn failed ' + e.message); return hostStatus('Tunnel not started: cloudflared missing'); }
  tunnelState = 'starting';
  tunnelMsg = `Starting https://${cfg.hostname}`;
  hostLog('tunnel spawn pid=' + tunnelProc.pid + ' host=' + cfg.hostname);
  hostStatus(`Tunnel starting for https://${cfg.hostname}`);
  tunnelProc.on('error', (e) => { tunnelState = 'error'; tunnelMsg = e.message; hostLog('tunnel error ' + e.message); hostStatus('Tunnel failed: ' + e.message); });
  tunnelProc.on('exit', (code) => {
    hostLog('tunnel exit code=' + code);
    tunnelProc = null;
    if (quitting || !readJsonFile(TUNNEL_FILE).token) { tunnelState = 'idle'; tunnelMsg = ''; return; }
    tunnelState = 'error';
    tunnelMsg = `Tunnel exited (${code}) — retrying`;
    tunnelRetry = Math.min(tunnelRetry + 1, 7);
    clearTimeout(tunnelTimer);
    tunnelTimer = setTimeout(startTunnel, 2000 * tunnelRetry);
  });
  setTimeout(() => { try { const tail = fs.readFileSync(TUNNEL_LOG, 'utf8').slice(-4000); /Registered tunnel connection/.test(tail) && tunnelProc && (tunnelRetry = 0, tunnelState = 'connected', tunnelMsg = `https://${cfg.hostname}`, hostStatus(`Tunnel up: https://${cfg.hostname}`)); } catch (_) {} }, 8000);
}
function stopTunnel() {
  clearTimeout(tunnelTimer);
  tunnelTimer = null;
  try { tunnelProc?.kill(); } catch (_) {}
  process.platform === 'win32' && tunnelProc?.pid && spawn('taskkill', ['/F', '/PID', String(tunnelProc.pid)], { stdio: 'ignore' }).on('error', () => {});
  tunnelProc = null;
  tunnelState = 'idle';
  tunnelMsg = '';
}
function startAutoUpdate() {
  if (!app.isPackaged) return;
  let autoUpdater;
  try { autoUpdater = require('electron-updater').autoUpdater; } catch (_) { return; }
  autoUpdater.autoDownload = true;
  autoUpdater.autoInstallOnAppQuit = true;
  autoUpdater.on('error', (e) => console.error('[amni-connect] update', e && e.message));
  autoUpdater.on('update-downloaded', (info) => hostStatus('Update ' + (info.version || '') + ' ready — restart to apply'));
  setTimeout(() => { autoUpdater.checkForUpdates().catch(() => {}); }, 8000);
}

app.whenReady().then(() => {
  ensureTray('Amni-Connect');
  ensureElevatedTask();
  spawnRust();
  createWindow();
  try {
    signalingServer = require('./server');
    if (signalingServer && typeof signalingServer.setRelayedInput === 'function') {
      signalingServer.setRelayedInput((data) => writeInput(data, 'relay'));
    }
    if (signalingServer && typeof signalingServer.setPairMeta === 'function') {
      signalingServer.setPairMeta(() => ({ hasTunnel: !!readJsonFile(TUNNEL_FILE).hostname, hasQuickTunnel: !!qtUrl }));
    }
    hostLog('signaling listening on ' + (process.env.PORT || 3389));
    startTunnel();
  } catch (e) {
    console.error('[amni-connect] signaling failed', e);
    hostLog('signaling failed ' + (e && e.message));
    hostStatus('Signaling failed to start: ' + (e && e.message));
  }
  startAutoUpdate();
  app.on('activate', () => BrowserWindow.getAllWindows().length === 0 && createWindow());
});

app.on('window-all-closed', () => {
  if (!quitting) return;
  teardownSession();
  if (process.platform !== 'darwin') app.quit();
});

const isTailscaleIp = (ip) => /^100\.(6[4-9]|[7-9]\d|1[01]\d|12[0-7])\./.test(String(ip || ''));
function detectAddresses() {
  const ifaces = os.networkInterfaces(), all = [];
  for (const name of Object.keys(ifaces)) for (const i of ifaces[name] || []) i.family === 'IPv4' && !i.internal && all.push({ name, address: i.address });
  const ts = all.find(x => isTailscaleIp(x.address) && /tailscale|ts|wg|utun/i.test(x.name)) || all.find(x => isTailscaleIp(x.address));
  const lan = all.find(x => !isTailscaleIp(x.address) && !x.address.startsWith('169.254.')) || all[0];
  return { lanIp: lan ? lan.address : 'localhost', tailscaleIp: ts ? ts.address : '' };
}
function getNetworkInfo() {
  const { lanIp, tailscaleIp } = detectAddresses();
  const tun = readJsonFile(TUNNEL_FILE), rem = readJsonFile(REMOTE_FILE);
  const envUrl = process.env.AMNI_CHAT_TURN_URL || '', envSec = process.env.AMNI_CHAT_TURN_SECRET || '';
  const fromEnv = !!(envUrl && envSec);
  return {
    lanIp,
    tailscaleIp,
    hostname: os.hostname(),
    mdns: (os.hostname().toLowerCase().replace(/[^a-z0-9-]/g, '') || 'amni-host') + '.local',
    port: Number(process.env.PORT) || 3389,
    platform: process.platform,
    userDataDir: USER_DATA,
    autostart: autostartEnabled(),
    tunnel: { hostname: String(tun.hostname || '').toLowerCase(), hasToken: !!tun.token, requirePasskey: !!tun.requirePasskey, state: tunnelState, message: tunnelMsg, cloudflaredFound: !!cloudflaredBin() },
    quickTunnel: { active: !!qtProc, url: qtUrl, state: qtState, message: qtMsg, cloudflaredFound: !!cloudflaredBin() },
    turn: { configured: fromEnv || !!(rem.turnUrl && rem.turnSecret), url: envUrl || rem.turnUrl || '', fromEnv }
  };
}
ipcMain.handle('get-local-ip', () => detectAddresses().lanIp);
ipcMain.handle('get-network-info', () => getNetworkInfo());
ipcMain.handle('get-os-readiness', () => getOsReadiness());
ipcMain.handle('set-autostart', (_, on) => ({ ok: setAutostart(!!on), autostart: autostartEnabled() }));
ipcMain.handle('start-quick-tunnel', () => startQuickTunnel());
ipcMain.handle('stop-quick-tunnel', () => { stopQuickTunnel(); return { ok: true, info: getNetworkInfo() }; });
ipcMain.handle('open-os-settings', async (_, target) => {
  const map = {
    'mac-screen': 'x-apple.systempreferences:com.apple.preference.security?Privacy_ScreenCapture',
    'mac-access': 'x-apple.systempreferences:com.apple.preference.security?Privacy_Accessibility',
    'ext-tailscale': 'https://tailscale.com/download',
    'ext-cloudflared': 'https://developers.cloudflare.com/cloudflare-one/connections/connect-networks/downloads/'
  };
  if (target === 'mac-request-access' && process.platform === 'darwin') { try { return { ok: true, trusted: systemPreferences.isTrustedAccessibilityClient(true) }; } catch (_) { return { ok: false }; } }
  const url = map[String(target || '')];
  if (!url) return { ok: false };
  try { await shell.openExternal(url); return { ok: true }; } catch (_) { return { ok: false }; }
});
ipcMain.handle('save-tunnel', (_, cfg) => {
  const hostname = String(cfg?.hostname || '').trim().replace(/^https?:\/\//i, '').replace(/\/.*$/, '').toLowerCase();
  if (!/^[a-z0-9][a-z0-9.-]*\.[a-z]{2,}$/.test(hostname)) return { ok: false, error: 'Enter a valid hostname like rd.yourdomain.com' };
  const prev = readJsonFile(TUNNEL_FILE);
  const token = String(cfg?.token || '').trim() || prev.token || '';
  const requirePasskey = !!cfg?.requirePasskey;
  try {
    fs.mkdirSync(USER_DATA, { recursive: true });
    fs.writeFileSync(TUNNEL_FILE, JSON.stringify({ hostname, token, requirePasskey }, null, 2), { mode: 0o600 });
  } catch (e) { return { ok: false, error: e.message || 'Could not save tunnel.json' }; }
  stopQuickTunnel();
  stopTunnel();
  tunnelRetry = 0;
  startTunnel();
  return { ok: true, info: getNetworkInfo() };
});
ipcMain.handle('clear-tunnel', () => {
  stopTunnel();
  try { fs.unlinkSync(TUNNEL_FILE); } catch (_) {}
  return { ok: true, info: getNetworkInfo() };
});
ipcMain.handle('save-remote-turn', (_, cfg) => {
  const turnUrl = String(cfg?.turnUrl || '').trim();
  if (!turnUrl) { try { fs.unlinkSync(REMOTE_FILE); } catch (_) {} return { ok: true, info: getNetworkInfo() }; }
  if (!/^turns?:/i.test(turnUrl)) return { ok: false, error: 'TURN URL must start with turn: or turns:' };
  const prev = readJsonFile(REMOTE_FILE);
  const turnSecret = String(cfg?.turnSecret || '').trim() || prev.turnSecret || '';
  if (!turnSecret) return { ok: false, error: 'Enter your TURN shared secret' };
  try {
    fs.mkdirSync(USER_DATA, { recursive: true });
    fs.writeFileSync(REMOTE_FILE, JSON.stringify({ turnUrl, turnSecret }, null, 2), { mode: 0o600 });
  } catch (e) { return { ok: false, error: e.message || 'Could not save remote.json' }; }
  return { ok: true, info: getNetworkInfo() };
});
ipcMain.handle('open-external', async (_, url) => {
  const u = String(url || '').trim();
  if (!/^https:\/\//i.test(u)) return { ok: false };
  try { await shell.openExternal(u); return { ok: true }; } catch (_) { return { ok: false }; }
});

// Thumbnails are what let the host UI show a live preview of each screen instead of
// making you guess whether the monitor you want is 1, 2 or 3. Capture cost scales with
// this size, so keep it small: it is a picker tile, not the stream.
const THUMB_SIZE = { width: 480, height: 270 };

// On a Wayland session Chromium lists screens through the xdg-desktop-portal:
// every getSources() opens a new ScreenCast session (KDE asks which screen to
// share) and returns one "Entire screen" for whatever was picked. Polling it
// for thumbnails piled up portal sessions, a failed one crashed Electron, and
// the in-app picker could not choose a screen anyway. The UI asks once, when
// hosting starts, and lets the desktop dialog do the picking.
const PORTAL_CAPTURE = process.platform === 'linux'
  && (process.env.XDG_SESSION_TYPE === 'wayland' || !!process.env.WAYLAND_DISPLAY);
ipcMain.handle('capture-mode', () => ({ portal: PORTAL_CAPTURE }));

// One capturer call at a time: overlapping portal sessions are what KDE refused.
let sourcesInFlight = null;
ipcMain.handle('get-sources', () => {
  if (!sourcesInFlight) sourcesInFlight = listSources().finally(() => { sourcesInFlight = null; });
  return sourcesInFlight;
});

async function listSources() {
  try {
    const sources = await desktopCapturer.getSources({ types: ['screen'], thumbnailSize: THUMB_SIZE });
    let displays = [], primaryId = null;
    try {
      displays = screen.getAllDisplays();
      primaryId = String(screen.getPrimaryDisplay().id);
    } catch (_) {}
    return sources.map((s, i) => {
      const d = displays.find(x => String(x.id) === String(s.display_id));
      const empty = !s.thumbnail || s.thumbnail.isEmpty();
      return {
        id: s.id,
        name: s.name,
        display_id: s.display_id,
        index: i + 1,
        primary: !!d && String(d.id) === primaryId,
        width: d ? Math.round(d.bounds.width * d.scaleFactor) : null,
        height: d ? Math.round(d.bounds.height * d.scaleFactor) : null,
        left: d ? Math.round(d.bounds.x * d.scaleFactor) : null,
        top: d ? Math.round(d.bounds.y * d.scaleFactor) : null,
        thumbnail: empty ? null : 'data:image/jpeg;base64,' + s.thumbnail.toJPEG(70).toString('base64')
      };
    });
  } catch (e) {
    console.error('[amni-connect] desktopCapturer failed:', e && e.message ? e.message : e);
    hostLog('desktopCapturer failed: ' + (e && e.message ? e.message : e));
    return [];
  }
}

let inputGate = { locked: false, viewOnly: false };
let lastP2pAt = 0;
const recentKeys = [];
function writeInput(event, src) {
  if (!event || inputGate.locked || inputGate.viewOnly) return false;
  const now = Date.now();
  if (src === 'p2p') lastP2pAt = now;
  else if (src === 'relay' && now - lastP2pAt < 80) return true;
  if (event.type === 'key-down' || event.type === 'key-up') {
    const sig = event.type + ':' + (event.key || '') + ':' + (event.code || '');
    for (let i = recentKeys.length - 1; i >= 0; i--) {
      if (now - recentKeys[i].t > 40) recentKeys.splice(i, 1);
      else if (recentKeys[i].sig === sig) return true;
    }
    recentKeys.push({ t: now, sig });
  }
  if (!rustClient || rustClient.destroyed) return false;
  try { rustClient.write(JSON.stringify(event) + '\n'); return true; } catch (_) { return false; }
}
ipcMain.on('send-input-event', (_, event) => { writeInput(event, 'p2p'); });
ipcMain.handle('send-input-event', (_, event) => ({ status: writeInput(event, 'p2p') ? 'sent' : 'no-backend' }));
ipcMain.on('input-gate', (_, g) => { inputGate = { locked: !!(g && g.locked), viewOnly: !!(g && g.viewOnly) }; });
ipcMain.on('hw-frame-ack', () => { hwPending = false; hwPendingAt = 0; });
ipcMain.on('renderer-log', (_, msg) => hostLog('ui ' + String(msg).slice(0, 400)));

ipcMain.handle('read-clipboard', () => clipboard.readText());
ipcMain.handle('write-clipboard', (_, text) => clipboard.writeText(text));
function waitRust(ms) {
  return rustReady ? Promise.resolve(true) : new Promise((resolve) => {
    const at = Date.now();
    const iv = setInterval(() => rustReady || Date.now() - at > ms ? (clearInterval(iv), resolve(rustReady)) : null, 100);
  });
}
// The Rust capturer is Windows-only; elsewhere it answers "unsupported", but
// only after the video client and hello timeout, which cost ~3 s per start.
ipcMain.handle('start-hw-capture', async (_, opts) => process.platform !== 'win32' ? { ok: false, reason: 'unsupported' } : (await waitRust(5000), new Promise((resolve) => {
  const done = (r) => { hwWanted = hwWanted || !!(r && r.ok); hwDead = false; resolve(r); };
  const t = setTimeout(() => { if (helloWait) { helloWait = null; done({ ok: false, reason: 'timeout' }); } }, 2800);
  helloWait = (msg) => { clearTimeout(t); done(msg); };
  connectVideoClient();
  if (!rustWrite({ type: 'capture-start', fps: opts?.fps, kbps: opts?.kbps, output: opts?.output || 0 })) {
    clearTimeout(t); helloWait = null; done({ ok: false, reason: 'no-backend' });
  }
})));
ipcMain.handle('update-hw-capture', (_, opts) => { rustWrite({ type: 'capture-update', fps: opts?.fps, kbps: opts?.kbps }); return { status: 'sent' }; });
ipcMain.handle('stop-hw-capture', () => { hwWanted = false; hwDead = false; rustWrite({ type: 'capture-stop' }); return { status: 'sent' }; });
ipcMain.handle('hw-idr', () => { rustWrite({ type: 'capture-idr' }); return { status: 'sent' }; });
ipcMain.handle('hide-to-tray', (_, label) => {
  if (!ensureTray(label || 'Amni-Connect · hosting')) return { status: 'no-tray' };
  trayHost = true;
  hideWindow();
  return { status: 'hidden' };
});
ipcMain.handle('set-tray-host', (_, on, label) => {
  trayHost = !!on;
  if (!on) trayOccupancy = 0;
  if (on) ensureTray(label || 'Amni-Connect · hosting');
  else if (tray) rebuildTrayMenu('Amni-Connect');
  return { status: trayHost ? 'tray' : 'window' };
});
ipcMain.handle('set-session-occupancy', (_, n, label) => {
  trayOccupancy = Number(n) || 0;
  if (trayHost || tray) rebuildTrayMenu(label || (trayOccupancy ? 'Amni-Connect · in session' : 'Amni-Connect'));
  return { status: 'ok', n: trayOccupancy };
});
ipcMain.handle('show-window', () => { showWindow(); return { status: 'shown' }; });


