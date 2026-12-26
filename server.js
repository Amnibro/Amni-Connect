try { process.loadEnvFile(); } catch (_) {}
const express = require('express');
const http = require('http');
const path = require('path');
const fs = require('fs');
const crypto = require('crypto');
const os = require('os');
const dgram = require('dgram');
const multer = require('multer');
const socketIo = require('socket.io');
const PKG_VER = (() => { try { return require('./package.json').version || '1.7.0'; } catch (_) { return '1.7.0'; } })();
let pairMeta = () => ({ hasTunnel: false, hasQuickTunnel: false });

const PORT = process.env.PORT || 3389;
const ALLOWED_ORIGINS = (!process.env.ALLOWED_ORIGINS || process.env.ALLOWED_ORIGINS === '*')
  ? '*'
  : process.env.ALLOWED_ORIGINS.split(',').map(s => s.trim());
const DATA_ROOT = process.env.APPDATA ? path.join(process.env.APPDATA, 'amni-connect') : __dirname;
const INBOX_DIR = process.env.INBOX_DIR || path.join(DATA_ROOT, 'received-files');
fs.mkdirSync(INBOX_DIR, { recursive: true });

const app = express();
const server = http.createServer(app);
const io = socketIo(server, { cors: { origin: ALLOWED_ORIGINS, methods: ['GET', 'POST'] }, maxHttpBufferSize: 4e6 });

const upload = multer({
  storage: multer.diskStorage({
    destination: (_, __, cb) => cb(null, INBOX_DIR),
    filename: (_, file, cb) => cb(null, `${Date.now()}_${crypto.randomBytes(4).toString('hex')}_${path.basename(file.originalname).replace(/[^\w.\-]/g, '_')}`)
  }),
  limits: { fileSize: 2 * 1024 * 1024 * 1024 },
  // roomId is appended before the file, so an upload must name a live room code.
  fileFilter: (req, _file, cb) => cb(null, rooms.has(roomCode(req.body && req.body.roomId)))
});

const auth = require('./auth').createAuth(DATA_ROOT);
app.use(express.json({ limit: '64kb' }));
auth.routes(app);
const gate = (req, res, next) => auth.allowed(req.headers) ? next() : res.status(401).json({ error: 'passkey required', authRequired: true });
const assets = new Map();
const asset = (rel) => assets.get(rel) || fs.readFileSync(path.join(__dirname, rel));
const SIO_DIR = path.join('node_modules', 'socket.io-client', 'dist');
app.get('/socket.io-client/:file', (req, res) => {
  const file = path.basename(String(req.params.file || ''));
  if (!/^[\w.-]+\.(js|map)$/.test(file)) return res.status(404).end();
  try {
    res.type(file.endsWith('.map') ? 'application/json' : 'application/javascript').send(asset(path.join(SIO_DIR, file)));
  } catch (_) { res.status(404).end(); }
});
app.get(['/', '/viewer'], (_, res) => {
  res.set('Cache-Control', 'no-store, no-cache, must-revalidate, proxy-revalidate');
  res.set('CDN-Cache-Control', 'no-store');
  res.set('Cloudflare-CDN-Cache-Control', 'no-store');
  res.set('Pragma', 'no-cache');
  res.set('Expires', '0');
  try {
    res.type('html').send(asset('viewer.html'));
  } catch (e) { res.status(500).type('text').send('viewer.html unreadable: ' + (e && e.message)); }
});
app.get('/manifest.webmanifest', (_, res) => { try { res.set('Cache-Control', 'public, max-age=300').type('application/manifest+json').send(asset('manifest.webmanifest')); } catch (_) { res.status(404).end(); } });
app.get('/sw.js', (_, res) => { try { res.set('Cache-Control', 'no-cache').type('application/javascript').send(asset('sw.js')); } catch (_) { res.status(404).end(); } });
app.get('/icon.png', (_, res) => { try { res.set('Cache-Control', 'public, max-age=86400').type('image/png').send(asset(path.join('assets', 'icon.png'))); } catch (_) { res.status(404).end(); } });
app.get('/icon-32.png', (_, res) => { try { res.set('Cache-Control', 'public, max-age=86400').type('image/png').send(asset(path.join('assets', 'icon-32.png'))); } catch (_) { res.status(404).end(); } });
app.get('/health', (_, res) => res.json({ status: 'ok', app: 'amni-connect', version: PKG_VER, name: os.hostname(), port: Number(PORT) }));
app.get('/pair-info', (req, res) => {
  const m = pairMeta() || {}, st = auth.status(req.headers), host = os.hostname().replace(/[^a-zA-Z0-9-]/g, '') || 'amni-host';
  res.set('Cache-Control', 'no-store').json({ app: 'amni-connect', version: PKG_VER, name: os.hostname(), port: Number(PORT), mdns: host.toLowerCase() + '.local', authRequired: !!st.required, passkeyEnabled: !!st.enabled, hasTunnel: !!m.hasTunnel, hasQuickTunnel: !!m.hasQuickTunnel });
});
app.get('/qr', async (req, res) => {
  const url = String(req.query.url || '');
  if (!/^https?:\/\//i.test(url)) return res.status(400).json({ error: 'url required' });
  try {
    const QR = require('qrcode');
    const png = await QR.toBuffer(url, { type: 'png', margin: 1, width: 240 });
    res.setHeader('Content-Type', 'image/png');
    res.setHeader('Cache-Control', 'no-store');
    res.end(png);
  } catch (e) { res.status(500).json({ error: String(e.message || e) }); }
});

app.post('/upload', gate, (req, res) => {
  upload.single('file')(req, res, (err) => {
    if (err) return res.status(400).json({ status: 'error', message: err.message });
    if (!req.file) return res.status(400).json({ status: 'error', message: 'No file received' });
    const roomId = (req.body.roomId || '').toUpperCase();
    const room = rooms.get(roomId);
    room?.host?.emit('file-received', { name: req.file.originalname, size: req.file.size, savedAs: req.file.filename });
    res.json({ status: 'ok', savedAs: req.file.filename });
  });
});

const rooms = new Map();
let relayedInput = null;
const ROOM_FILE = path.join(DATA_ROOT, 'room.json');
const roomCode = (s) => String(s || '').trim().toUpperCase().replace(/\s+/g, '-').replace(/[^A-Z0-9-]/g, '');
function persistRoom(id) {
  try { fs.writeFileSync(ROOM_FILE, JSON.stringify({ id })); } catch (_) {}
}
function loadStickyRoom() {
  try {
    const id = roomCode(JSON.parse(fs.readFileSync(ROOM_FILE, 'utf8')).id);
    if (id.length >= 4) rooms.set(id, { host: null, viewers: new Set() });
  } catch (_) {}
}
loadStickyRoom();
function viewerInfo(socket) {
  const sess = auth.session(socket.handshake.headers);
  const ip = sockIp(socket);
  const cf = String((socket.handshake.headers && socket.handshake.headers['cf-connecting-ip']) || '').trim();
  const from = cf || ip || '';
  return { id: socket.id, label: (sess && sess.n) || from || 'viewer', from };
}
function viewersOf(room) {
  return [...room.viewers].filter((v) => v.connected).map(viewerInfo);
}
function emitOccupancy(room) {
  if (room.host && room.host.connected) room.host.emit('session-viewers', viewersOf(room));
}
function claimRoom(socket, id) {
  const existing = rooms.get(id);
  if (existing) {
    if (existing.host && existing.host !== socket && existing.host.connected) return null;
    const hostChanged = existing.host !== socket;
    if (existing.host && existing.host !== socket) { try { existing.host.leave(id); } catch (_) {} }
    existing.host = socket;
    socket.join(id);
    persistRoom(id);
    socket.emit('room-created', id);
    if (hostChanged) {
      for (const v of existing.viewers) { if (v.connected) socket.emit('viewer-joined', viewerInfo(v)); }
    }
    emitOccupancy(existing);
    return id;
  }
  rooms.set(id, { host: socket, viewers: new Set() });
  socket.join(id);
  persistRoom(id);
  socket.emit('room-created', id);
  socket.emit('session-viewers', []);
  return id;
}

server.on('error', (err) => {
  if (err?.code === 'EADDRINUSE') {
    console.warn(`Amni-Connect signaling already running on port ${PORT}, reusing existing instance`);
    return;
  }
  console.error('Amni-Connect signaling server error:', err);
});

// Room codes are the only secret while REQUIRE_PASSKEY is off: cap wrong guesses per client.
const joinFails = new Map(), JOIN_FAIL_MAX = 20, JOIN_FAIL_WINDOW_MS = 10 * 60 * 1000;
function clientKey(socket) {
  const ip = sockIp(socket);
  const cf = String((socket.handshake.headers && socket.handshake.headers['cf-connecting-ip']) || '').trim();
  return cf && /^(127\.0\.0\.1|::1)$/.test(ip) ? cf : ip;
}
function sockIp(socket) {
  let a = socket.handshake?.address || socket.conn?.remoteAddress || '';
  if (a.startsWith('::ffff:')) a = a.slice(7);
  return a;
}
function lanIp(ip) {
  if (!ip) return '';
  if (ip.startsWith('10.') || ip.startsWith('192.168.') || ip.startsWith('169.254.')) return ip;
  if (/^100\.(6[4-9]|[7-9]\d|1[01]\d|12[0-7])\./.test(ip)) return ip;
  const m = String(ip).match(/^172\.(\d+)\./);
  return m && +m[1] >= 16 && +m[1] <= 31 ? ip : '';
}
const TURN_TTL_SECS = 86400;
const REMOTE_FILE = path.join(DATA_ROOT, 'remote.json');
function remoteTurn() { try { return JSON.parse(fs.readFileSync(REMOTE_FILE, 'utf8')); } catch (_) { return {}; } }
function iceServers() {
  const servers = [{ urls: ['stun:stun.l.google.com:19302', 'stun:stun1.l.google.com:19302'] }];
  const cfg = remoteTurn();
  const secret = process.env.AMNI_CHAT_TURN_SECRET || cfg.turnSecret || '', url = process.env.AMNI_CHAT_TURN_URL || cfg.turnUrl || '';
  if (!secret || !url) return { iceServers: servers, ttlSecs: TURN_TTL_SECS, turn: false };
  const username = `${Math.floor(Date.now() / 1000) + TURN_TTL_SECS}:amni`;
  const credential = crypto.createHmac('sha1', secret).update(username).digest('base64');
  servers.push({ urls: [url], username, credential });
  return { iceServers: servers, ttlSecs: TURN_TTL_SECS, turn: true };
}
app.get('/ice-servers', gate, (_, res) => { res.set('Cache-Control', 'no-store'); res.json(iceServers()); });
app.get('/rooms', (req, res) => {
  if (!auth.isLoopback(req)) return res.status(403).json({ error: 'host window only' });
  res.json({ rooms: [...rooms].map(([id, r]) => ({ id, host: !!(r.host && r.host.connected), viewers: r.viewers.size, people: viewersOf(r) })) });
});
io.on('connection', (socket) => {
  const mine = lanIp(sockIp(socket));
  if (mine) socket.emit('your-lan', mine);
  socket.on('create-room', (customId) => {
    if (auth.isRemote(socket.handshake.headers)) return socket.emit('error', 'Hosting is only available from the host window');
    let id = roomCode(customId);
    if (id.length < 4) id = crypto.randomUUID().slice(0, 8).toUpperCase();
    // A host reconnecting to its own fixed room code must RECLAIM it, not
    // silently drift to a random id -- that stranded the PC under an unguessable room and
    // looked like "no room" from the phone. Only bump to a random id if a LIVE host holds it.
    if (!claimRoom(socket, id)) claimRoom(socket, crypto.randomUUID().slice(0, 8).toUpperCase());
  });

  socket.on('join-room', (roomId) => {
    if (!auth.allowed(socket.handshake.headers)) { socket.emit('auth-required'); return socket.emit('error', 'Passkey required'); }
    const who = clientKey(socket), now = Date.now(), fails = joinFails.get(who);
    if (fails && now - fails.t < JOIN_FAIL_WINDOW_MS && fails.n >= JOIN_FAIL_MAX) return socket.emit('error', 'Too many wrong room codes - try again later');
    const id = roomCode(roomId);
    const room = rooms.get(id);
    if (!room) {
      const f = fails && now - fails.t < JOIN_FAIL_WINDOW_MS ? fails : { n: 0, t: now };
      f.n++; joinFails.set(who, f);
      if (joinFails.size > 5000) for (const [k, v] of joinFails) if (now - v.t >= JOIN_FAIL_WINDOW_MS) joinFails.delete(k);
      return socket.emit('error', 'Room not found');
    }
    socket.join(id);
    room.viewers.add(socket);
    socket.emit('room-joined', id);
    if (room.host && room.host.connected) {
      room.host.emit('viewer-joined', viewerInfo(socket));
      emitOccupancy(room);
      const vLan = lanIp(sockIp(socket));
      const hLan = lanIp(sockIp(room.host));
      if (hLan) socket.emit('peer-lan', hLan);
      if (vLan) room.host.emit('peer-lan', vLan);
    }
  });

  socket.on('kick-viewer', (data) => {
    const id = roomCode(data && data.roomId);
    const room = rooms.get(id);
    if (!room || room.host !== socket) return;
    const want = data && data.viewerId;
    for (const v of [...room.viewers]) {
      if (!v.connected) continue;
      if (want && want !== '*' && v.id !== want) continue;
      try { v.emit('kicked', { roomId: id }); } catch (_) {}
      setTimeout(() => { try { v.disconnect(true); } catch (_) {} }, 30);
    }
  });

  const route = (ev) => socket.on(ev, (data) => {
    if (!data) return;
    const room = rooms.get(roomCode(data.roomId));
    const out = { ...data, from: socket.id };
    if (room && room.host === socket) return (data.to ? socket.to(String(data.to)) : socket.to(data.roomId)).emit(ev, out);
    if (room && room.host && room.host.connected) return room.host.emit(ev, out);
    socket.to(data.roomId).emit(ev, out);
  });
  ['offer', 'answer', 'ice-candidate'].forEach(route);
  socket.on('sv', (data) => {
    const room = data && rooms.get(roomCode(data.roomId));
    if (!room || !auth.allowed(socket.handshake.headers)) return;
    if (room.host === socket) return data.to && [...room.viewers].some(v => v.id === String(data.to)) && socket.to(String(data.to)).emit('sv', data);
    if (room.viewers.has(socket) && room.host && room.host.connected && ['want', 'ack', 'key', 'stop'].includes(data.t)) room.host.emit('sv', { t: data.t, seq: Number(data.seq) || 0, roomId: data.roomId, from: socket.id });
  });

  socket.on('input-event', (data) => {
    if (!auth.allowed(socket.handshake.headers)) return socket.emit('input-dropped', { reason: 'passkey required' });
    const room = rooms.get(roomCode(data.roomId));
    // Never drop input silently -- a dead relay used to look identical to a working one,
    // because video rides WebRTC peer-to-peer and keeps flowing after signaling dies.
    if (!room) return socket.emit('input-dropped', { roomId: data.roomId, reason: 'no-room' });
    if (!room.viewers.has(socket)) return socket.emit('input-dropped', { roomId: data.roomId, reason: 'not-joined' });
    if (relayedInput) relayedInput(data);
    if (room.host && room.host.connected) room.host.emit('input-event', data);
  });

  socket.on('disconnect', () => {
    for (const [, room] of rooms) {
      // Keep the room. An 8s delete made "Room not found" the default after a
      // renderer crash or a quiet socket drop; video on an old viewer kept working
      // so it looked like the host was up. The next phone then missed the code.
      if (room.host === socket) room.host = null;
      else if (room.viewers.has(socket)) {
        room.viewers.delete(socket);
        if (room.host && room.host.connected) room.host.emit('viewer-left', { id: socket.id });
        emitOccupancy(room);
      }
    }
  });
});

// RDP scanners on forwarded :3389 stall without HTTP headers. A 5s headersTimeout
// also dropped Cloudflare tunnel keep-alives (cloudflared -> localhost:3389), which
// the edge reports as HTTP 502. Give proxies a minute; disable the socket idle timer.
server.headersTimeout = 60000;
server.requestTimeout = 0;
server.keepAliveTimeout = 65000;
server.timeout = 0;
server.on('connection', (sock) => {
  const ip = sock.remoteAddress || '';
  if (ip === '127.0.0.1' || ip === '::1' || ip === '::ffff:127.0.0.1') sock.setTimeout(0);
});
const mdnsName = (s) => Buffer.concat([...String(s).split('.').filter(Boolean).map((p) => { const b = Buffer.from(p.slice(0, 63)); return Buffer.concat([Buffer.from([b.length]), b]); }), Buffer.from([0])]);
const mdnsRr = (name, type, cls, ttl, rdata) => { const h = Buffer.alloc(10); h.writeUInt16BE(type, 0); h.writeUInt16BE(cls, 2); h.writeUInt32BE(ttl, 4); h.writeUInt16BE(rdata.length, 8); return Buffer.concat([mdnsName(name), h, rdata]); };
const mdnsTxt = (pairs) => Buffer.concat(pairs.map((s) => { const b = Buffer.from(s.slice(0, 250)); return Buffer.concat([Buffer.from([b.length]), b]); }));
const primaryLanV4 = () => { const ifs = os.networkInterfaces(), hit = []; for (const n of Object.keys(ifs)) for (const i of ifs[n] || []) i.family === 'IPv4' && !i.internal && !i.address.startsWith('169.254.') && !/^100\.(6[4-9]|[7-9]\d|1[01]\d|12[0-7])\./.test(i.address) && hit.push(i.address); return hit[0] || ''; };
let mdnsSock = null, mdnsTimer = null;
function mdnsPacket() {
  const ip = primaryLanV4(), port = (server.address() && server.address().port) || Number(PORT) || 3389;
  if (!ip) return null;
  const hostSlug = (os.hostname().toLowerCase().replace(/[^a-z0-9-]/g, '') || 'amni-host').slice(0, 48);
  const srvType = '_amni-connect._tcp.local', inst = `${hostSlug}._amni-connect._tcp.local`, target = `${hostSlug}.local`;
  const ptr = mdnsRr(srvType, 12, 0x0001, 120, mdnsName(inst));
  const srvHead = Buffer.alloc(6); srvHead.writeUInt16BE(0, 0); srvHead.writeUInt16BE(0, 2); srvHead.writeUInt16BE(port, 4);
  const srv = mdnsRr(inst, 33, 0x8001, 120, Buffer.concat([srvHead, mdnsName(target)]));
  const txt = mdnsRr(inst, 16, 0x8001, 120, mdnsTxt([`v=${PKG_VER}`, `port=${port}`, `name=${os.hostname().slice(0, 48)}`]));
  const aData = Buffer.from(ip.split('.').map((n) => Number(n) & 255));
  const a = aData.length === 4 ? mdnsRr(target, 1, 0x8001, 120, aData) : Buffer.alloc(0);
  const hdr = Buffer.alloc(12); hdr.writeUInt16BE(0x8400, 2); hdr.writeUInt16BE(aData.length === 4 ? 4 : 3, 6);
  return Buffer.concat([hdr, ptr, srv, txt, a]);
}
function stopMdns() { clearInterval(mdnsTimer); mdnsTimer = null; try { mdnsSock && mdnsSock.close(); } catch (_) {} mdnsSock = null; }
function startMdns() {
  if (process.env.AMNI_NO_MDNS === '1' || mdnsSock) return;
  try {
    const s = dgram.createSocket({ type: 'udp4', reuseAddr: true });
    s.on('error', () => stopMdns());
    s.on('message', (msg) => {
      if (msg.length < 12 || (msg.readUInt16BE(2) & 0x8000)) return;
      const needle = Buffer.from('amni-connect');
      if (msg.indexOf(needle) === -1 && msg.indexOf(Buffer.from(os.hostname().toLowerCase().replace(/[^a-z0-9-]/g, ''))) === -1) return;
      const pkt = mdnsPacket();
      pkt && s.send(pkt, 0, pkt.length, 5353, '224.0.0.251', () => {});
    });
    s.bind(5353, () => {
      try { s.addMembership('224.0.0.251'); s.setMulticastTTL(255); } catch (_) {}
      const send = () => { const pkt = mdnsPacket(); pkt && s.send(pkt, 0, pkt.length, 5353, '224.0.0.251', () => {}); };
      send();
      mdnsTimer = setInterval(send, 30000);
      mdnsTimer.unref && mdnsTimer.unref();
      s.unref && s.unref();
    });
    mdnsSock = s;
  } catch (_) { stopMdns(); }
}
server.on('close', stopMdns);
server.listen(PORT, '0.0.0.0', () => { startMdns(); console.log(`Amni-Connect signaling server on port ${PORT}\nMobile viewer: http://<your-ip>:${PORT}/viewer`); });
server.setRelayedInput = (fn) => { relayedInput = fn; };
server.setPairMeta = (fn) => { typeof fn === 'function' && (pairMeta = fn); };
module.exports = server;
