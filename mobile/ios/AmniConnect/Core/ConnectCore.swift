import Foundation
struct ParsedPair {
    let origin: String
    let code: String
    let enroll: String
    let name: String
    let hostClass: Int
    var valid: Bool { !origin.isEmpty && hostClass > 0 }
    var modeLabel: String { hostClass == 2 ? "tailscale" : hostClass == 3 ? "quick" : hostClass == 4 ? "remote" : "lan" }
}
struct SavedHost: Identifiable, Equatable {
    var id: String { origin }
    let origin: String
    let code: String
    let name: String
    let mode: String
}
enum ConnectCore {
    private static let ready: Void = { ac_init_core() }()
    private static func ptr(_ d: Data) -> UInt64 { d.withUnsafeBytes { UInt64(UInt(bitPattern: $0.baseAddress)) } }
    private static func callOut(_ cap: Int, _ body: (UInt64, Int32) -> Int32) -> String {
        _ = ready
        var buf = [UInt8](repeating: 0, count: cap)
        let n = buf.withUnsafeMutableBytes { Int(body(UInt64(UInt(bitPattern: $0.baseAddress)), Int32(cap))) }
        return n > 0 ? String(decoding: buf.prefix(n), as: UTF8.self) : ""
    }
    static func sanitizeCode(_ s: String) -> String {
        let d = Data(s.utf8)
        return callOut(128) { ac_sanitize_room_code(ptr(d), Int32(d.count), $0, $1) }
    }
    static func roomCodeOk(_ s: String) -> Bool {
        _ = ready; let d = Data(s.utf8); return ac_room_code_ok(ptr(d), Int32(d.count)) != 0
    }
    static func classifyHost(_ s: String) -> Int {
        _ = ready; let d = Data(s.utf8); return Int(ac_classify_host(ptr(d), Int32(d.count)))
    }
    static func isCleartextAllowed(_ s: String) -> Bool {
        _ = ready; let d = Data(s.utf8); return ac_is_cleartext_allowed(ptr(d), Int32(d.count)) != 0
    }
    static func parsePairUrl(_ raw: String) -> ParsedPair {
        let d = Data(raw.utf8)
        let out = callOut(4096) { ac_parse_pair_url(ptr(d), Int32(d.count), $0, $1) }
        let p = out.split(separator: "\n", omittingEmptySubsequences: false).map(String.init)
        return p.count >= 5 ? ParsedPair(origin: p[0], code: p[1], enroll: p[2], name: p[3], hostClass: Int(p[4]) ?? 0) : ParsedPair(origin: "", code: "", enroll: "", name: "", hostClass: 0)
    }
    static func buildViewerUrl(origin: String, code: String, enroll: String) -> String {
        let od = Data(origin.utf8), cd = Data(code.utf8), ed = Data(enroll.utf8)
        return callOut(2048) { ac_build_viewer_url(ptr(od), Int32(od.count), ptr(cd), Int32(cd.count), ptr(ed), Int32(ed.count), $0, $1) }
    }
    static func upsertHost(list: String, name: String, origin: String, code: String, mode: String) -> String {
        let ld = Data(list.utf8), nd = Data(name.utf8), od = Data(origin.utf8), cd = Data(code.utf8), md = Data(mode.utf8)
        return callOut(16384) { ac_upsert_host_tsv(ptr(ld), Int32(ld.count), ptr(nd), Int32(nd.count), ptr(od), Int32(od.count), ptr(cd), Int32(cd.count), ptr(md), Int32(md.count), $0, $1) }
    }
    static func removeHost(list: String, origin: String) -> String {
        let ld = Data(list.utf8), od = Data(origin.utf8)
        return callOut(16384) { ac_remove_host_tsv(ptr(ld), Int32(ld.count), ptr(od), Int32(od.count), $0, $1) }
    }
    static func parseTsv(_ tsv: String) -> [SavedHost] {
        tsv.split(separator: "\n").compactMap { line in
            let p = line.split(separator: "\t", omittingEmptySubsequences: false).map(String.init)
            guard !p.isEmpty && !p[0].isEmpty else { return nil }
            return SavedHost(origin: p[0], code: p.count > 1 ? p[1] : "", name: p.count > 2 && !p[2].isEmpty ? p[2] : p[0], mode: p.count > 3 ? p[3] : "lan")
        }
    }
}
