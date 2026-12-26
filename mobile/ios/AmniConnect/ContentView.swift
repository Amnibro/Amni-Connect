import SwiftUI
import AVFoundation
import LocalAuthentication
import Network
import WebKit
struct ActiveSession: Identifiable {
    let id = UUID()
    let url: URL
    let name: String
}
struct NearbyHost: Identifiable {
    let id: String
    let name: String
    let origin: String
}
final class LanBrowser: ObservableObject {
    @Published var hosts: [NearbyHost] = []
    private var browser: NWBrowser?
    func start() {
        guard browser == nil else { return }
        let b = NWBrowser(for: .bonjour(type: "_amni-connect._tcp", domain: nil), using: .tcp)
        b.browseResultsChangedHandler = { [weak self] results, _ in
            var found: [NearbyHost] = []
            for r in results {
                if case let .service(name, _, _, _) = r.endpoint {
                    let conn = NWConnection(to: r.endpoint, using: .tcp)
                    conn.stateUpdateHandler = { state in
                        if case .ready = state, case let .hostPort(host, port)? = conn.currentPath?.remoteEndpoint {
                            let clean = "\(host)".split(separator: "%").first.map(String.init) ?? ""
                            conn.cancel()
                            guard !clean.isEmpty && !clean.contains(":") else { return }
                            let origin = "http://\(clean):\(port)"
                            DispatchQueue.main.async {
                                if let s = self, !s.hosts.contains(where: { $0.origin == origin }) {
                                    s.hosts.append(NearbyHost(id: origin, name: name, origin: origin))
                                }
                            }
                        } else if case .failed = state { conn.cancel() }
                    }
                    conn.start(queue: .global())
                }
            }
            if results.isEmpty { DispatchQueue.main.async { self?.hosts = found } }
        }
        b.start(queue: .main)
        browser = b
    }
    func stop() { browser?.cancel(); browser = nil }
}
struct ContentView: View {
    @Binding var incomingUrl: URL?
    @AppStorage("saved_hosts_tsv") private var hostsTsv = ""
    @AppStorage("lock_enabled") private var lockEnabled = false
    @StateObject private var lan = LanBrowser()
    @State private var unlocked = false
    @State private var showQr = false
    @State private var showAdd = false
    @State private var addName = ""
    @State private var addAddr = ""
    @State private var addCode = ""
    @State private var alertMsg: String? = nil
    @State private var session: ActiveSession? = nil
    private var saved: [SavedHost] { ConnectCore.parseTsv(hostsTsv) }
    var body: some View {
        NavigationStack {
            ZStack {
                Color(red: 0.043, green: 0.051, blue: 0.063).ignoresSafeArea()
                if lockEnabled && !unlocked {
                    VStack(spacing: 16) {
                        Text("AMNI-CONNECT").font(.headline).tracking(2)
                        Button("Unlock Saved Computers") { authenticate() }.buttonStyle(.borderedProminent).tint(Color(red: 0.204, green: 0.827, blue: 0.6))
                    }
                } else {
                    ScrollView {
                        VStack(alignment: .leading, spacing: 18) {
                            HStack {
                                Rectangle().fill(Color(red: 0.204, green: 0.827, blue: 0.6)).frame(width: 9, height: 9)
                                Text("AMNI-CONNECT").font(.subheadline.bold()).tracking(2)
                                Spacer()
                                Text("v1.7.0").font(.caption).foregroundStyle(.secondary)
                            }
                            Text("Self-hosted remote desktop. Scan a QR, tap a nearby Mac/PC, or enter a Tailscale, tunnel, or custom server address.").font(.footnote).foregroundStyle(.secondary)
                            HStack(spacing: 10) {
                                Button { showQr = true } label: { Text("Scan QR").frame(maxWidth: .infinity).padding(.vertical, 10) }.buttonStyle(.borderedProminent).tint(Color(red: 0.204, green: 0.827, blue: 0.6)).foregroundStyle(.black)
                                Button { addName = ""; addAddr = ""; addCode = ""; showAdd = true } label: { Text("Add Computer").frame(maxWidth: .infinity).padding(.vertical, 10) }.buttonStyle(.bordered)
                            }
                            sectionTitle("NEARBY COMPUTERS (WI-FI)")
                            if lan.hosts.isEmpty {
                                cardBox { Text("Searching local Wi-Fi for Amni-Connect hosts…").font(.caption).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading) }
                            } else {
                                cardBox {
                                    ForEach(lan.hosts) { h in
                                        HStack {
                                            VStack(alignment: .leading) { Text(h.name).font(.subheadline.bold()); Text(h.origin).font(.caption2).foregroundStyle(.secondary) }
                                            Spacer()
                                            Button("Pair") { addName = h.name; addAddr = h.origin; addCode = ""; showAdd = true }.buttonStyle(.borderedProminent).tint(Color(red: 0.204, green: 0.827, blue: 0.6)).foregroundStyle(.black)
                                        }
                                    }
                                }
                            }
                            sectionTitle("SAVED COMPUTERS")
                            if saved.isEmpty {
                                cardBox { Text("No computers saved yet. Scan the desktop QR code or tap Add Computer.").font(.caption).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading) }
                            } else {
                                ForEach(saved) { h in
                                    cardBox {
                                        HStack {
                                            VStack(alignment: .leading, spacing: 2) {
                                                Text(h.name).font(.subheadline.bold()).lineLimit(1)
                                                Text("\(h.origin) • \(h.mode.uppercased())\(h.code.isEmpty ? "" : " • \(h.code)")").font(.caption2).foregroundStyle(.secondary).lineLimit(1)
                                            }
                                            Spacer()
                                            Button("Connect") { openHost(origin: h.origin, code: h.code, enroll: "", name: h.name) }.buttonStyle(.borderedProminent).tint(Color(red: 0.204, green: 0.827, blue: 0.6)).foregroundStyle(.black)
                                        }
                                    }
                                    .contextMenu {
                                        Button("Edit") { addName = h.name; addAddr = h.origin; addCode = h.code; showAdd = true }
                                        Button("Remove", role: .destructive) { hostsTsv = ConnectCore.removeHost(list: hostsTsv, origin: h.origin) }
                                    }
                                }
                            }
                            cardBox { Toggle("Require Face ID / passcode to open", isOn: $lockEnabled).font(.subheadline) }
                            Text("Public hosts require HTTPS. LAN and Tailscale (100.64/10, *.ts.net) allow direct local links. No cloud server is defaulted.").font(.caption2).foregroundStyle(.secondary)
                        }.padding(18)
                    }
                }
            }
        }
        .onAppear { lockEnabled ? authenticate() : (unlocked = true); lan.start() }
        .onDisappear { lan.stop() }
        .onChange(of: incomingUrl) { _, url in if let u = url { handleRaw(u.absoluteString); incomingUrl = nil } }
        .sheet(isPresented: $showQr) { QrScannerSheet { code in showQr = false; handleRaw(code) } }
        .sheet(isPresented: $showAdd) {
            NavigationStack {
                Form {
                    TextField("Computer name (optional)", text: $addName)
                    TextField("LAN IP, Tailscale 100.x, https:// tunnel, or link", text: $addAddr).textInputAutocapitalization(.never).autocorrectionDisabled()
                    TextField("Room code", text: $addCode).textInputAutocapitalization(.characters).autocorrectionDisabled()
                }
                .navigationTitle("Connect to Computer")
                .toolbar {
                    ToolbarItem(placement: .cancellationAction) { Button("Cancel") { showAdd = false } }
                    ToolbarItem(placement: .confirmationAction) { Button("Connect") { submitAdd() } }
                }
            }
        }
        .fullScreenCover(item: $session) { s in ViewerScreen(session: s) { session = nil } }
        .alert("Amni-Connect", isPresented: Binding(get: { alertMsg != nil }, set: { if !$0 { alertMsg = nil } })) { Button("OK", role: .cancel) {} } message: { Text(alertMsg ?? "") }
    }
    private func sectionTitle(_ s: String) -> some View { Text(s).font(.caption2.bold()).tracking(1.4).foregroundStyle(Color(red: 0.784, green: 0.608, blue: 0.306)) }
    private func cardBox<C: View>(@ViewBuilder _ content: () -> C) -> some View {
        VStack(alignment: .leading, spacing: 8) { content() }.padding(12).frame(maxWidth: .infinity, alignment: .leading).background(Color(red: 0.067, green: 0.078, blue: 0.094)).overlay(RoundedRectangle(cornerRadius: 10).stroke(Color(red: 0.18, green: 0.204, blue: 0.239), lineWidth: 1)).clipShape(RoundedRectangle(cornerRadius: 10))
    }
    private func authenticate() {
        let ctx = LAContext(); var err: NSError?
        guard ctx.canEvaluatePolicy(.deviceOwnerAuthentication, error: &err) else { unlocked = true; return }
        ctx.evaluatePolicy(.deviceOwnerAuthentication, localizedReason: "Unlock your saved computers") { ok, _ in DispatchQueue.main.async { unlocked = ok } }
    }
    private func submitAdd() {
        let parsed = ConnectCore.parsePairUrl(addAddr)
        guard parsed.valid else { alertMsg = "Enter a valid IP, Tailscale address, or https:// URL."; return }
        let code = addCode.trimmingCharacters(in: .whitespaces).isEmpty ? parsed.code : ConnectCore.sanitizeCode(addCode)
        let name = addName.trimmingCharacters(in: .whitespaces).isEmpty ? parsed.name : addName.trimmingCharacters(in: .whitespaces)
        showAdd = false
        if !parsed.enroll.isEmpty || ConnectCore.roomCodeOk(code) { saveAndOpen(parsed, code: code, name: name) }
        else { hostsTsv = ConnectCore.upsertHost(list: hostsTsv, name: name, origin: parsed.origin, code: code, mode: parsed.modeLabel); alertMsg = "Saved. Enter a room code of at least 4 characters to connect." }
    }
    private func handleRaw(_ raw: String) {
        let p = ConnectCore.parsePairUrl(raw)
        guard p.valid else { alertMsg = "Invalid pairing link or QR code."; return }
        if !p.enroll.isEmpty || ConnectCore.roomCodeOk(p.code) { saveAndOpen(p, code: p.code, name: p.name) }
        else { addName = p.name; addAddr = p.origin; addCode = p.code; showAdd = true }
    }
    private func saveAndOpen(_ p: ParsedPair, code: String, name: String) {
        let label = name.isEmpty ? p.origin.replacingOccurrences(of: "https://", with: "").replacingOccurrences(of: "http://", with: "") : name
        hostsTsv = ConnectCore.upsertHost(list: hostsTsv, name: label, origin: p.origin, code: code, mode: p.modeLabel)
        openHost(origin: p.origin, code: code, enroll: p.enroll, name: label)
    }
    private func openHost(origin: String, code: String, enroll: String, name: String) {
        guard !origin.hasPrefix("http://") || ConnectCore.isCleartextAllowed(origin) else { alertMsg = "Public hosts must use https://."; return }
        let raw = ConnectCore.buildViewerUrl(origin: origin, code: code, enroll: enroll)
        guard let url = URL(string: raw) else { alertMsg = "Invalid viewer URL."; return }
        session = ActiveSession(url: url, name: name)
    }
}
struct QrScannerSheet: UIViewControllerRepresentable {
    let onCode: (String) -> Void
    func makeUIViewController(context: Context) -> QrVC { let vc = QrVC(); vc.onCode = onCode; return vc }
    func updateUIViewController(_ uiViewController: QrVC, context: Context) {}
}
final class QrVC: UIViewController, AVCaptureMetadataOutputObjectsDelegate {
    var onCode: ((String) -> Void)?
    private let cap = AVCaptureSession()
    private var sent = false
    override func viewDidLoad() {
        super.viewDidLoad(); view.backgroundColor = .black
        guard let dev = AVCaptureDevice.default(for: .video), let input = try? AVCaptureDeviceInput(device: dev), cap.canAddInput(input) else { dismiss(animated: true); return }
        cap.addInput(input)
        let out = AVCaptureMetadataOutput()
        if cap.canAddOutput(out) { cap.addOutput(out); out.setMetadataObjectsDelegate(self, queue: .main); out.metadataObjectTypes = [.qr] }
        let layer = AVCaptureVideoPreviewLayer(session: cap); layer.videoGravity = .resizeAspectFill; layer.frame = view.bounds; view.layer.addSublayer(layer)
        DispatchQueue.global(qos: .userInitiated).async { self.cap.startRunning() }
    }
    override func viewWillDisappear(_ animated: Bool) { super.viewWillDisappear(animated); cap.stopRunning() }
    func metadataOutput(_ output: AVCaptureMetadataOutput, didOutput objects: [AVMetadataObject], from connection: AVCaptureConnection) {
        guard !sent, let obj = objects.first as? AVMetadataMachineReadableCodeObject, let s = obj.stringValue, !s.isEmpty else { return }
        sent = true; cap.stopRunning(); onCode?(s)
    }
}
struct ViewerScreen: View {
    let session: ActiveSession
    let onClose: () -> Void
    var body: some View {
        ViewerWebView(url: session.url, onClose: onClose).ignoresSafeArea().statusBarHidden(true)
            .onAppear { UIApplication.shared.isIdleTimerDisabled = true }
            .onDisappear { UIApplication.shared.isIdleTimerDisabled = false }
    }
}
struct ViewerWebView: UIViewRepresentable {
    let url: URL
    let onClose: () -> Void
    func makeCoordinator() -> Coord { Coord(onClose: onClose) }
    func makeUIView(context: Context) -> WKWebView {
        let cfg = WKWebViewConfiguration()
        cfg.allowsInlineMediaPlayback = true
        cfg.mediaTypesRequiringUserActionForPlayback = []
        ["closeViewer", "toggleOrientation", "setKeepAwake", "onSessionState"].forEach { cfg.userContentController.add(context.coordinator, name: $0) }
        let w = WKWebView(frame: .zero, configuration: cfg)
        w.backgroundColor = .black; w.isOpaque = false; w.navigationDelegate = context.coordinator
        w.load(URLRequest(url: url))
        return w
    }
    func updateUIView(_ uiView: WKWebView, context: Context) {}
    final class Coord: NSObject, WKScriptMessageHandler, WKNavigationDelegate {
        let onClose: () -> Void
        init(onClose: @escaping () -> Void) { self.onClose = onClose }
        func userContentController(_ uc: WKUserContentController, didReceive msg: WKScriptMessage) {
            if msg.name == "closeViewer" { onClose() }
            else if msg.name == "setKeepAwake" { UIApplication.shared.isIdleTimerDisabled = (msg.body as? Bool) ?? true }
            else if msg.name == "toggleOrientation", let ws = UIApplication.shared.connectedScenes.first as? UIWindowScene {
                let toLand = !ws.interfaceOrientation.isLandscape
                ws.requestGeometryUpdate(.iOS(interfaceOrientations: toLand ? .landscape : .portrait)) { _ in }
            }
        }
        func webView(_ wv: WKWebView, decidePolicyFor nav: WKNavigationAction, decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
            guard let u = nav.request.url else { decisionHandler(.cancel); return }
            let scheme = (u.scheme ?? "").lowercased()
            if scheme == "http" && !ConnectCore.isCleartextAllowed(u.absoluteString) { decisionHandler(.cancel); return }
            decisionHandler(scheme == "http" || scheme == "https" ? .allow : .cancel)
        }
    }
}
