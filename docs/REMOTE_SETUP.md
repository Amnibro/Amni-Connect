# Remote Access Setup (Off-LAN / Over the Internet)

By default, Amni-Connect works on your local Wi-Fi/LAN with zero configuration (`http://<your-lan-ip>:3389`). Because there is no central Amni-Scient cloud server in the middle, reaching your PC from away requires one of three self-hosted paths below.

You can open this guide and configure everything right inside the app by clicking **Off-LAN Setup** in the host window.

---

## Which option should I pick?

| Option | Router setup? | Viewer needs VPN? | Works on cellular / CGNAT? | Best for |
| --- | --- | --- | --- | --- |
| **1. Tailscale (Recommended)** | None | Yes (Tailscale app) | Yes, directly | Reaching your own computers with minimum setup |
| **2. Cloudflare Tunnel** | None | No (any browser) | Yes (add TURN if cellular blocks UDP) | Permanent `https://` URL on your own domain + device passkeys |
| **3. Port Forward / DDNS** | Yes (router TCP forward) | No (any browser) | Depends on ISP / CGNAT | Full direct control without Tailscale or Cloudflare |

---

## Option 0: Mobile App & Local Wi-Fi Auto-Discovery (Zero Setup)

Install the **Amni-Connect** mobile app (Android APK or iOS) — or add `/viewer` to your Home Screen as a PWA. On the same Wi-Fi, desktop broadcasts `_amni-connect._tcp.local` via mDNS so the mobile app lists your PC automatically under **Nearby Computers**. Tap your PC, enter the room code, or scan the QR code shown in the host window.

Deep links use `amni-connect://pair?origin=...&code=...&name=...`. The app enforces HTTPS on all public hosts while permitting LAN and Tailscale (`100.64/10`, `*.ts.net`) connections locally.

## Option 0b: All-OS Desktop Readiness Check

Open **Off-LAN Setup → 0. OS Setup** inside Amni-Connect on Windows, macOS, or Linux:
- **Windows:** Elevated input task check, port `3389` RDP collision warning, Tailscale/`cloudflared` detection, and login autostart.
- **macOS:** One-click **Screen Recording** and **Accessibility** System Settings buttons, bundled `amni-control` check, and Login Item toggle.
- **Linux:** Wayland/PipeWire vs X11 check, `/dev/uinput` writable check (`sudo usermod -aG input $USER`), and XDG autostart toggle.

---

## Option 1: Tailscale (Recommended — Easiest, No Router Setup)

Tailscale builds a private encrypted WireGuard mesh between your own devices. Nothing is exposed to the public internet, you never touch router settings, you avoid port `3389` collisions, and direct UDP works over cellular without needing a TURN server.

1. Download and install [Tailscale](https://tailscale.com/download) on the **host PC** and on your **phone or remote laptop**.
2. Sign into the **same Tailscale account** on both devices.
3. Open **Amni-Connect** on the host PC. It automatically detects your Tailscale `100.x.y.z` address and shows a green **Use Tailscale (`100.x.y.z`)** button (also available under **Off-LAN Setup → 1. Tailscale**).
4. Click **Use Tailscale** and click **Start Hosting**.
5. Scan the QR code or open the invite link (`http://100.x.y.z:3389/viewer?...`) on your remote phone or laptop while Tailscale is connected.

**Tip:** You can also use a Tailscale MagicDNS name (for example `my-pc.tailnet-name.ts.net`) in the **Pairing address** field.

---

## Option 2: Cloudflare Tunnel (Own Domain, Any Browser, No VPN)

A Cloudflare Tunnel gives your host PC a permanent `https://` URL on your own domain without opening any ports on your router. Amni-Connect launches `cloudflared` automatically once saved.

1. Install [`cloudflared`](https://developers.cloudflare.com/cloudflare-one/connections/connect-networks/downloads/) on the host PC:
   - **Windows:** `winget install Cloudflare.cloudflared` (or run the official `.msi` installer).
   - **Linux:** install `cloudflared` from Cloudflare's package repo or GitHub releases so it is on `PATH` (`/usr/bin/cloudflared` or `/usr/local/bin/cloudflared`).
2. In [Cloudflare Zero Trust](https://one.dash.cloudflare.com/), go to **Networks → Tunnels → Create a tunnel → Cloudflared**.
3. Copy the tunnel token (`eyJ...`) shown in the install command (`cloudflared service install <TOKEN>`).
4. Under **Public Hostname**, add a hostname (for example `rd.yourdomain.com`) pointing to:
   - **Type:** `HTTP`
   - **URL:** `localhost:3389`
5. In **Amni-Connect**, click **Off-LAN Setup → 2. Cloudflare Tunnel**, enter your hostname and tunnel token, keep **Require enrolled device passkey for remote viewers** checked (recommended for public URLs), and click **Save & Start Tunnel**.
6. Start hosting. The **Remote access (Cloudflare Tunnel)** section shows an **Enroll a device** button — click it and scan the enrollment QR on your phone/laptop to register a hardware passkey (Face ID / Touch ID / Windows Hello).

All settings are stored locally with owner-only permissions (`0600`) in:
- **Windows:** `%APPDATA%\amni-connect\tunnel.json`
- **Linux:** `~/.config/amni-connect/tunnel.json`

---

## Option 3: Router Port Forwarding & DDNS (Advanced)

If you prefer direct access without Tailscale or Cloudflare:

> **Windows port `3389` warning:** Port `3389` is also Windows Remote Desktop's default port and is constantly scanned on the public internet. If Windows RDP is enabled, either disable Windows RDP or forward a different **external** port on your router (for example external TCP `34389` → internal TCP `3389`). Always use a long custom room code (`10+` characters).

1. Give the host PC a **static LAN IP** (DHCP reservation) in your router admin page (Amni-Connect displays your current LAN IP under **Off-LAN Setup → 3. Port Forward & TURN**).
2. Forward **TCP** from your chosen external port (for example `34389`, or `3389` if RDP is off) to `<host-lan-ip>:3389`.
3. Allow inbound TCP `3389` in your OS firewall:
   - **Windows PowerShell (Admin):**
     ```powershell
     New-NetFirewallRule -DisplayName "Amni-Connect" -Direction Inbound -Protocol TCP -LocalPort 3389 -Action Allow
     ```
   - **Linux (UFW):**
     ```bash
     sudo ufw allow 3389/tcp
     ```
4. Set up a free DDNS hostname (such as DuckDNS) pointing to your home IP, or note your public IP.
5. In **Amni-Connect**, open **Off-LAN Setup → 3. Port Forward & TURN** (or edit **Pairing address** directly), enter `your-ddns.org:34389` (or `your-ddns.org` if external port is `3389`), and click **Use Address**.

---

## Optional: Self-Hosted TURN Relay (If Cellular Data Shows a Black Screen)

Signaling connects over HTTP/WebSocket, while video and input flow peer-to-peer over WebRTC UDP. On strict cellular or corporate networks (symmetric NAT), direct WebRTC hole-punching can fail even after the room joins cleanly.

- **Tailscale users** almost never need TURN because Tailscale's WireGuard mesh already handles NAT traversal.
- **Cloudflare Tunnel or Port Forward users** hitting strict NAT can run their own [`coturn`](https://github.com/coturn/coturn) instance on a small VPS with `use-auth-secret` enabled, then open **Off-LAN Setup → 3. Port Forward & TURN** and save:
  - **TURN Server URL:** `turn:turn.yourdomain.com:3478` (or `turns:turn.yourdomain.com:5349`)
  - **TURN Shared Secret:** your `coturn` `static-auth-secret`

Alternatively, set `AMNI_CHAT_TURN_URL` and `AMNI_CHAT_TURN_SECRET` in `.env` or your service environment. Changes saved via the UI take effect immediately without restarting.

---

## Joining from Another Computer or Phone

- **Phone / Tablet / Any Browser:** Scan the QR code or open the invite link (`http://100.x.y.z:3389/viewer?code=YOURCODE` or `https://rd.yourdomain.com/viewer?code=YOURCODE`).
- **Desktop App (PC-to-PC):** Open Amni-Connect, switch to the **Join** tab, enter the host's LAN IP, Tailscale `100.x` IP, or `https://` URL (or paste the entire invite link to auto-fill both fields), enter the Room Code, and click **Join Remote Session**.
  - If the remote host has the **device passkey** gate enabled, click **Open in Browser for Passkey** to unlock via WebAuthn in your browser.

---

## Troubleshooting

- **Link shows `LAN only`:** Your Pairing address is still a private `192.168.x.x` / `10.x.x.x` address. Open **Off-LAN Setup** and switch to Tailscale, Cloudflare Tunnel, or DDNS.
- **`Cannot reach host` off-LAN:** Check that Tailscale is connected on both devices, or that `cloudflared` is running (`tunnel.log` in your Amni-Connect config folder), or that your router port forward and OS firewall allow TCP `3389`.
- **Signaling connects, room joins, but screen stays black on cellular:** Symmetric NAT is blocking direct WebRTC UDP. Use **Tailscale** (recommended) or configure a self-hosted **TURN** server under **Off-LAN Setup → 3. Port Forward & TURN**.
- **Windows port `3389` already in use:** Windows Remote Desktop is listening on `3389`. Disable Windows RDP or launch Amni-Connect with a different `PORT` environment variable.
