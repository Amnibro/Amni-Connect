# Amni-Connect — E2EE Rust + Electron Remote Desktop

![License](https://img.shields.io/badge/License-CC%20BY--NC%204.0-00ffaa)
![Source](https://img.shields.io/badge/Source-Available-lightgrey)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-informational)

**A secure, self-hosted alternative to Windows Remote Desktop and TeamViewer.**

## Download

**[Releases → latest](https://github.com/Amnibro/Amni-Connect/releases/latest)**

| Platform | Install |
| --- | --- |
| **Windows** | [Amni-Connect-Setup.exe](https://github.com/Amnibro/Amni-Connect/releases/latest/download/Amni-Connect-Setup.exe) — run it, allow UAC. If SmartScreen warns: **More info → Run anyway**. |
| **Linux (AppImage)** | [Amni-Connect.AppImage](https://github.com/Amnibro/Amni-Connect/releases/latest/download/Amni-Connect.AppImage) — `chmod +x` then run. Works on most distros. |
| **Debian / Ubuntu / Mint** | [Amni-Connect.deb](https://github.com/Amnibro/Amni-Connect/releases/latest/download/Amni-Connect.deb) — `sudo apt install ./Amni-Connect.deb` |
| **Fedora / RHEL / openSUSE** | [Amni-Connect.rpm](https://github.com/Amnibro/Amni-Connect/releases/latest/download/Amni-Connect.rpm) — `sudo dnf install ./Amni-Connect.rpm` |

Linux one-liner (downloads the AppImage into `~/.local/bin` and adds a desktop entry):

```bash
curl -fsSL https://raw.githubusercontent.com/Amnibro/Amni-Connect/main/scripts/install-linux.sh | bash
```

Use `| bash -s -- --deb` or `| bash -s -- --rpm` for distro packages instead. No npm or cargo required. The viewer works in any modern browser on phone, tablet, or desktop.

## Quick Start (Same Wi-Fi / LAN)

1. Install and launch **Amni-Connect** on the computer you want to control.
2. Pick a screen (and optionally set a persistent room code) and click **Start Hosting (Share Screen)**.
3. On your phone or second device, scan the QR code, open the invite link in a browser, or switch to the **Join** tab in another Amni-Connect window and enter the host IP + room code.

## Remote Access (Off-LAN / Over the Internet)

Amni-Connect has **no central cloud server** — you control your own off-LAN path. Click **Off-LAN Setup** right inside the app for live detection and built-in configuration, or follow the full **[Remote Access Setup Guide](docs/REMOTE_SETUP.md)**:

1. **Tailscale (Recommended — easiest, zero router config):** Install [Tailscale](https://tailscale.com/download) on the host PC and your phone/laptop under the same account. Amni-Connect auto-detects your `100.x.y.z` Tailscale IP and gives you a one-click **Use Tailscale** button. Works on cellular/CGNAT with no port forwarding and no TURN server needed.
2. **Cloudflare Tunnel (Own domain, any browser, no VPN):** Install `cloudflared`, create a tunnel in Cloudflare Zero Trust pointing `rd.yourdomain.com` to `http://localhost:3389`, then open **Off-LAN Setup → 2. Cloudflare Tunnel** in Amni-Connect to save your hostname, tunnel token, and optional **device passkey** lock. Amni-Connect runs `cloudflared` automatically and lets you enroll phones via QR.
3. **Port Forwarding / DDNS + Optional TURN:** Forward external TCP (e.g. `34389` → internal `3389` to avoid Windows RDP port `3389` collisions and scanners), allow TCP `3389` in your firewall, and set your DDNS `host:port` as the Pairing address. If cellular strict NAT blocks direct WebRTC video, save your self-hosted `coturn` URL + secret under **Off-LAN Setup → 3. Port Forward & TURN**.

See **[docs/REMOTE_SETUP.md](docs/REMOTE_SETUP.md)** for full step-by-step instructions and troubleshooting.

## Architecture

- **Electron Host** — Cross-platform desktop app (Windows, Linux, macOS), screen capture, WebRTC peer, and built-in Off-LAN Setup wizard.
- **Rust Input Process (`amni-control`)** — Tokio TCP service on `127.0.0.1:7878` (`enigo` / Windows HW capture), auto-started by Electron.
- **Embedded Signaling Server (`server.js`)** — Express + Socket.IO on port `3389` (rooms, WebRTC SDP/ICE signaling, QR generator, optional passkey auth & TURN config). Never sees video frames or keystrokes.
- **WebRTC (DTLS-SRTP)** — End-to-end encrypted screen stream, clipboard sync, and low-latency input channels.

### Project Structure

```
Amni-Connect/
├── main.js              # Electron main process, input manager, tunnel & network IPC
├── preload.js           # Secure IPC bridge
├── index.html           # Host/Join UI + in-app Off-LAN Setup wizard
├── viewer.html          # Browser & mobile viewer
├── server.js            # Embedded signaling server + ICE/TURN endpoint
├── auth.js              # Self-hosted WebAuthn passkey gate for tunnels
├── docs/REMOTE_SETUP.md # Step-by-step off-LAN setup guide
├── rust/
│   ├── Cargo.toml
│   └── src/main.rs      # Rust input & HW capture service
└── package.json
```

### Run from source (developers)

1. Install Node dependencies:
   ```bash
   npm ci
   ```
2. Build the Rust input controller:
   ```bash
   cd rust && cargo build --release && cd ..
   ```
3. Launch the Electron app (starts signaling and `amni-control` automatically):
   ```bash
   npm start
   ```

### Linux setup notes

**Packaged installs** (AppImage / `.deb` / `.rpm`) already include `amni-control`. Runtime libs for input:

```bash
# Debian / Ubuntu / Mint (also pulled by the .deb)
sudo apt install libxdo3 libxkbcommon0 libxtst6

# Fedora
sudo dnf install libxdo libxkbcommon libXtst
```

AppImage needs FUSE (`libfuse2` on Ubuntu 22+, or use `--appimage-extract-and-run`). On Wayland, screen capture uses PipeWire via xdg-desktop-portal.

**Building from source** requires the `-dev` packages before `cargo build`:

```bash
# Debian / Ubuntu
sudo apt install libxdo-dev libxkbcommon-dev libxtst-dev pkg-config

# Fedora
sudo dnf install libxdo-devel libxkbcommon-devel libXtst-devel
```

## License

**Source-available under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/).**

Allowed:
- Personal use
- Self-hosting on your own hardware
- Study, modify, fork, redistribute with attribution
- Security audit and research

Not allowed (without a commercial license):
- Commercial hosted services, SaaS offerings, or managed-remote-desktop products built on this code
- Reselling binaries or derivative products
- Bundling into a for-profit offering

> Source-available, not permissive. The source is public so you can trust it and self-host; the NC clause is how the project stays sustainable. Commercial licenses are cheap and friendly — email **amnibro7@gmail.com**.

See [`LICENSE`](LICENSE) for the full text + trademark notice.

## Links

- Product page — https://amni-scient.com/amni-connect
- Remote setup guide — [docs/REMOTE_SETUP.md](docs/REMOTE_SETUP.md)
- Privacy policy — https://amni-scient.com/privacy-connect
- Contact — amnibro7@gmail.com
- Support — https://ko-fi.com/amnibro
