package com.amni.connect;
public final class ConnectCore {
    static { System.loadLibrary("amni_connect_he"); }
    public static final int CLASS_INVALID = 0;
    public static final int CLASS_LAN = 1;
    public static final int CLASS_TAILSCALE = 2;
    public static final int CLASS_QUICK_TUNNEL = 3;
    public static final int CLASS_PUBLIC = 4;
    public static final class ParsedPair {
        public final String origin, code, enroll, name;
        public final int hostClass;
        public ParsedPair(String o, String c, String e, String n, int k) { origin = o; code = c; enroll = e; name = n; hostClass = k; }
        public boolean valid() { return origin != null && !origin.isEmpty() && hostClass > 0; }
        public String modeLabel() { return hostClass == CLASS_TAILSCALE ? "tailscale" : hostClass == CLASS_QUICK_TUNNEL ? "quick" : hostClass == CLASS_PUBLIC ? "remote" : "lan"; }
    }
    public static ParsedPair parsePairUrl(String raw) {
        String out = nativeParsePairUrl(raw == null ? "" : raw);
        if (out == null || out.isEmpty()) return new ParsedPair("", "", "", "", 0);
        String[] p = out.split("\n", -1);
        int cls = 0;
        if (p.length >= 5) { try { cls = Integer.parseInt(p[4].trim()); } catch (NumberFormatException ignored) {} }
        return new ParsedPair(p.length > 0 ? p[0] : "", p.length > 1 ? p[1] : "", p.length > 2 ? p[2] : "", p.length > 3 ? p[3] : "", cls);
    }
    public static String sanitizeCode(String s) { return nativeSanitizeCode(s == null ? "" : s); }
    public static boolean roomCodeOk(String s) { return nativeRoomCodeOk(s == null ? "" : s); }
    public static boolean roomCodeStrong(String s) { return nativeRoomCodeStrong(s == null ? "" : s); }
    public static int classifyHost(String s) { return nativeClassifyHost(s == null ? "" : s); }
    public static boolean isCleartextAllowed(String s) { return nativeCleartextAllowed(s == null ? "" : s); }
    public static String buildPairUri(String origin, String code, String name) { return nativeBuildPairUri(origin == null ? "" : origin, code == null ? "" : code, name == null ? "" : name); }
    public static String buildViewerUrl(String origin, String code, String enroll) { return nativeBuildViewerUrl(origin == null ? "" : origin, code == null ? "" : code, enroll == null ? "" : enroll); }
    public static int pickMode(int lan, int ts, int tun, int qt) { return nativePickMode(lan, ts, tun, qt); }
    public static String upsertHost(String list, String name, String origin, String code, String mode) { return nativeUpsertHost(list == null ? "" : list, name == null ? "" : name, origin == null ? "" : origin, code == null ? "" : code, mode == null ? "" : mode); }
    public static String removeHost(String list, String origin) { return nativeRemoveHost(list == null ? "" : list, origin == null ? "" : origin); }
    private static native String nativeSanitizeCode(String s);
    private static native boolean nativeRoomCodeOk(String s);
    private static native boolean nativeRoomCodeStrong(String s);
    private static native int nativeClassifyHost(String s);
    private static native boolean nativeCleartextAllowed(String s);
    private static native String nativeParsePairUrl(String s);
    private static native String nativeBuildPairUri(String o, String c, String n);
    private static native String nativeBuildViewerUrl(String o, String c, String e);
    private static native int nativePickMode(int lan, int ts, int tun, int qt);
    private static native String nativeUpsertHost(String list, String name, String origin, String code, String mode);
    private static native String nativeRemoveHost(String list, String origin);
}
