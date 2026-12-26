package com.amni.connect;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.KeyguardManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.net.nsd.NsdManager;
import android.net.nsd.NsdServiceInfo;
import android.net.wifi.WifiManager;
import android.os.Bundle;
import android.text.InputType;
import android.text.TextUtils;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;
import java.net.InetAddress;
import java.util.LinkedHashMap;
import java.util.Map;
public class MainActivity extends Activity {
    private static final String PREFS = "amni_connect_prefs", KEY_HOSTS = "saved_hosts_tsv", KEY_LOCK = "lock_enabled", SRV_TYPE = "_amni-connect._tcp.";
    private static final int REQ_QR = 41, REQ_AUTH = 42;
    private static final int BG = Color.parseColor("#0B0D10"), SURF = Color.parseColor("#111418"), SUNK = Color.parseColor("#161A20"), LINE = Color.parseColor("#2E343D"), INK = Color.parseColor("#EDEFF2"), MUT = Color.parseColor("#8E959E"), GOLD = Color.parseColor("#C89B4E"), EMER = Color.parseColor("#34D399"), BAD = Color.parseColor("#FF6B6B");
    private SharedPreferences prefs;
    private LinearLayout nearbyBox, savedBox;
    private TextView nearbyHint;
    private NsdManager nsd;
    private NsdManager.DiscoveryListener discListener;
    private WifiManager.MulticastLock mcastLock;
    private final Map<String, Nearby> nearby = new LinkedHashMap<>();
    private boolean unlocked = false, authPending = false;
    private static final class Nearby {
        final String name, origin;
        final int port;
        Nearby(String n, String o, int p) { name = n; origin = o; port = p; }
    }
    @Override protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        prefs = getSharedPreferences(PREFS, MODE_PRIVATE);
        buildUi();
        if (prefs.getBoolean(KEY_LOCK, false) && !unlocked) { requestUnlock(); return; }
        unlocked = true;
        handleIntent(getIntent());
    }
    @Override protected void onNewIntent(Intent intent) { super.onNewIntent(intent); setIntent(intent); handleIntent(intent); }
    @Override protected void onResume() { super.onResume(); paintSaved(); if (unlocked) startDiscovery(); }
    @Override protected void onPause() { stopDiscovery(); super.onPause(); }
    private void requestUnlock() {
        KeyguardManager km = (KeyguardManager) getSystemService(KEYGUARD_SERVICE);
        if (km == null || !km.isDeviceSecure()) { unlocked = true; handleIntent(getIntent()); return; }
        Intent i = km.createConfirmDeviceCredentialIntent("Unlock Amni-Connect", "Verify to access your saved computers");
        if (i == null) { unlocked = true; handleIntent(getIntent()); return; }
        authPending = true;
        startActivityForResult(i, REQ_AUTH);
    }
    private int dp(int v) { return Math.round(TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, v, getResources().getDisplayMetrics())); }
    private GradientDrawable box(int fill, int stroke, int rad) { GradientDrawable g = new GradientDrawable(); g.setColor(fill); g.setCornerRadius(dp(rad)); g.setStroke(stroke != 0 ? dp(1) : 0, stroke); return g; }
    private TextView txt(String s, int sizeSp, int color, boolean bold) {
        TextView t = new TextView(this);
        t.setText(s); t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sizeSp); t.setTextColor(color);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }
    private Button btn(String s, int bg, int fg, View.OnClickListener l) {
        Button b = new Button(this);
        b.setText(s); b.setAllCaps(false); b.setTextColor(fg); b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        b.setTypeface(Typeface.DEFAULT_BOLD); b.setBackground(box(bg, bg == SUNK ? LINE : 0, 8));
        b.setPadding(dp(14), dp(12), dp(14), dp(12)); b.setOnClickListener(l);
        return b;
    }
    private void buildUi() {
        ScrollView sv = new ScrollView(this);
        sv.setBackgroundColor(BG);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(18), dp(20), dp(18), dp(28));
        LinearLayout hdr = new LinearLayout(this);
        hdr.setOrientation(LinearLayout.HORIZONTAL);
        hdr.setGravity(Gravity.CENTER_VERTICAL);
        View dot = new View(this);
        dot.setBackgroundColor(EMER);
        LinearLayout.LayoutParams dlp = new LinearLayout.LayoutParams(dp(9), dp(9));
        dlp.rightMargin = dp(10);
        hdr.addView(dot, dlp);
        TextView title = txt("AMNI-CONNECT", 15, INK, true);
        title.setLetterSpacing(0.14f);
        hdr.addView(title, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        TextView ver = txt("v1.7.0", 11, MUT, false);
        hdr.addView(ver);
        root.addView(hdr);
        TextView sub = txt("Self-hosted remote desktop. Scan a QR, tap a nearby PC, or enter a Tailscale / tunnel / custom server address.", 13, MUT, false);
        LinearLayout.LayoutParams slp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        slp.topMargin = dp(8); slp.bottomMargin = dp(16);
        root.addView(sub, slp);
        LinearLayout actions = new LinearLayout(this);
        actions.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout.LayoutParams bl = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        bl.rightMargin = dp(8);
        actions.addView(btn("Scan QR", EMER, Color.parseColor("#04150E"), v -> startActivityForResult(new Intent(this, QrScanActivity.class), REQ_QR)), bl);
        actions.addView(btn("Add Computer", SUNK, INK, v -> showAddDialog("", "", "")), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        root.addView(actions);
        TextView nHdr = txt("NEARBY COMPUTERS (WI-FI)", 11, GOLD, true);
        nHdr.setLetterSpacing(0.12f);
        LinearLayout.LayoutParams nlp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        nlp.topMargin = dp(22); nlp.bottomMargin = dp(8);
        root.addView(nHdr, nlp);
        nearbyBox = new LinearLayout(this);
        nearbyBox.setOrientation(LinearLayout.VERTICAL);
        nearbyBox.setBackground(box(SURF, LINE, 10));
        nearbyBox.setPadding(dp(12), dp(12), dp(12), dp(12));
        nearbyHint = txt("Searching local network for Amni-Connect hosts…", 12, MUT, false);
        nearbyBox.addView(nearbyHint);
        root.addView(nearbyBox);
        TextView sHdr = txt("SAVED COMPUTERS", 11, GOLD, true);
        sHdr.setLetterSpacing(0.12f);
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        clp.topMargin = dp(22); clp.bottomMargin = dp(8);
        root.addView(sHdr, clp);
        savedBox = new LinearLayout(this);
        savedBox.setOrientation(LinearLayout.VERTICAL);
        root.addView(savedBox);
        LinearLayout lockRow = new LinearLayout(this);
        lockRow.setOrientation(LinearLayout.HORIZONTAL);
        lockRow.setGravity(Gravity.CENTER_VERTICAL);
        lockRow.setBackground(box(SURF, LINE, 10));
        lockRow.setPadding(dp(14), dp(10), dp(14), dp(10));
        LinearLayout.LayoutParams llp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        llp.topMargin = dp(24);
        lockRow.addView(txt("Require device lock to open", 13, INK, false), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        Switch lockSw = new Switch(this);
        lockSw.setChecked(prefs.getBoolean(KEY_LOCK, false));
        lockSw.setOnCheckedChangeListener((b, on) -> prefs.edit().putBoolean(KEY_LOCK, on).apply());
        lockRow.addView(lockSw);
        root.addView(lockRow, llp);
        TextView foot = txt("Public hosts require HTTPS. LAN and Tailscale (100.64/10, *.ts.net) allow direct local links. No cloud server is required or defaulted.", 11, MUT, false);
        LinearLayout.LayoutParams flp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        flp.topMargin = dp(14);
        root.addView(foot, flp);
        sv.addView(root);
        setContentView(sv);
        paintSaved();
    }
    private void paintNearby() {
        nearbyBox.removeAllViews();
        if (nearby.isEmpty()) { nearbyBox.addView(nearbyHint); return; }
        for (Nearby n : nearby.values()) {
            LinearLayout row = new LinearLayout(this);
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);
            row.setPadding(dp(4), dp(8), dp(4), dp(8));
            LinearLayout meta = new LinearLayout(this);
            meta.setOrientation(LinearLayout.VERTICAL);
            meta.addView(txt(n.name, 14, INK, true));
            meta.addView(txt(n.origin + " • Wi-Fi", 11, MUT, false));
            row.addView(meta, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
            Button go = btn("Pair", EMER, Color.parseColor("#04150E"), v -> showAddDialog(n.name, n.origin, ""));
            row.addView(go);
            nearbyBox.addView(row);
        }
    }
    private void paintSaved() {
        if (savedBox == null) return;
        savedBox.removeAllViews();
        String tsv = prefs.getString(KEY_HOSTS, "");
        if (tsv == null || tsv.trim().isEmpty()) {
            TextView e = txt("No computers saved yet. Scan the QR code on your desktop or tap Add Computer.", 12, MUT, false);
            e.setBackground(box(SURF, LINE, 10));
            e.setPadding(dp(14), dp(14), dp(14), dp(14));
            savedBox.addView(e);
            return;
        }
        String[] lines = tsv.split("\n");
        for (String line : lines) {
            if (line.trim().isEmpty()) continue;
            String[] p = line.split("\t", -1);
            String origin = p.length > 0 ? p[0] : "", code = p.length > 1 ? p[1] : "", name = p.length > 2 && !p[2].isEmpty() ? p[2] : origin, mode = p.length > 3 ? p[3] : "lan";
            LinearLayout card = new LinearLayout(this);
            card.setOrientation(LinearLayout.HORIZONTAL);
            card.setGravity(Gravity.CENTER_VERTICAL);
            card.setBackground(box(SURF, LINE, 10));
            card.setPadding(dp(14), dp(12), dp(12), dp(12));
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            lp.bottomMargin = dp(8);
            LinearLayout meta = new LinearLayout(this);
            meta.setOrientation(LinearLayout.VERTICAL);
            TextView tvName = txt(name, 15, INK, true);
            tvName.setSingleLine(true); tvName.setEllipsize(TextUtils.TruncateAt.END);
            TextView tvSub = txt(origin + " • " + mode.toUpperCase() + (code.isEmpty() ? "" : " • " + code), 11, MUT, false);
            tvSub.setSingleLine(true); tvSub.setEllipsize(TextUtils.TruncateAt.MIDDLE);
            meta.addView(tvName); meta.addView(tvSub);
            card.addView(meta, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
            Button conn = btn("Connect", EMER, Color.parseColor("#04150E"), v -> openHost(origin, code, "", name));
            LinearLayout.LayoutParams bp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            bp.leftMargin = dp(10);
            card.addView(conn, bp);
            card.setOnClickListener(v -> openHost(origin, code, "", name));
            card.setOnLongClickListener(v -> {
                new AlertDialog.Builder(this).setTitle(name).setItems(new String[]{"Edit", "Connect", "Remove"}, (d, idx) -> {
                    if (idx == 0) showAddDialog(name, origin, code);
                    else if (idx == 1) openHost(origin, code, "", name);
                    else { prefs.edit().putString(KEY_HOSTS, ConnectCore.removeHost(prefs.getString(KEY_HOSTS, ""), origin)).apply(); paintSaved(); }
                }).show();
                return true;
            });
            savedBox.addView(card, lp);
        }
    }
    private void showAddDialog(String initName, String initAddr, String initCode) {
        LinearLayout form = new LinearLayout(this);
        form.setOrientation(LinearLayout.VERTICAL);
        form.setPadding(dp(18), dp(10), dp(18), dp(4));
        EditText eName = field("Computer name (optional)", initName, InputType.TYPE_CLASS_TEXT);
        EditText eAddr = field("LAN IP, Tailscale 100.x, https:// tunnel, or paste link", initAddr, InputType.TYPE_TEXT_VARIATION_URI);
        EditText eCode = field("Room code", initCode, InputType.TYPE_TEXT_FLAG_CAP_CHARACTERS);
        form.addView(eName); form.addView(eAddr); form.addView(eCode);
        new AlertDialog.Builder(this).setTitle("Connect to Computer").setView(form)
            .setNegativeButton("Cancel", null)
            .setPositiveButton("Connect", (d, w) -> {
                String rawAddr = eAddr.getText().toString().trim();
                ConnectCore.ParsedPair parsed = ConnectCore.parsePairUrl(rawAddr);
                if (!parsed.valid()) { Toast.makeText(this, "Enter a valid IP, Tailscale address, or https:// URL", Toast.LENGTH_LONG).show(); return; }
                String code = eCode.getText().toString().trim().isEmpty() ? parsed.code : ConnectCore.sanitizeCode(eCode.getText().toString());
                String name = eName.getText().toString().trim().isEmpty() ? parsed.name : eName.getText().toString().trim();
                if (!parsed.enroll.isEmpty() || ConnectCore.roomCodeOk(code)) {
                    saveAndOpen(parsed, code, name);
                } else {
                    prefs.edit().putString(KEY_HOSTS, ConnectCore.upsertHost(prefs.getString(KEY_HOSTS, ""), name, parsed.origin, code, parsed.modeLabel())).apply();
                    paintSaved();
                    Toast.makeText(this, "Saved — enter a room code of at least 4 characters to connect", Toast.LENGTH_LONG).show();
                }
            }).show();
    }
    private EditText field(String hint, String val, int type) {
        EditText e = new EditText(this);
        e.setHint(hint); e.setText(val); e.setInputType(type); e.setSingleLine(true);
        return e;
    }
    private void handleIntent(Intent intent) {
        Uri data = intent != null ? intent.getData() : null;
        if (data == null) return;
        handleRawLink(data.toString());
    }
    private void handleRawLink(String raw) {
        ConnectCore.ParsedPair p = ConnectCore.parsePairUrl(raw);
        if (!p.valid()) { Toast.makeText(this, "Invalid pairing link or QR code", Toast.LENGTH_LONG).show(); return; }
        if (!p.enroll.isEmpty() || ConnectCore.roomCodeOk(p.code)) saveAndOpen(p, p.code, p.name);
        else showAddDialog(p.name, p.origin, p.code);
    }
    private void saveAndOpen(ConnectCore.ParsedPair p, String code, String name) {
        String label = name == null || name.isEmpty() ? p.origin.replaceFirst("^https?://", "") : name;
        String next = ConnectCore.upsertHost(prefs.getString(KEY_HOSTS, ""), label, p.origin, code, p.modeLabel());
        prefs.edit().putString(KEY_HOSTS, next).apply();
        paintSaved();
        openHost(p.origin, code, p.enroll, label);
    }
    private void openHost(String origin, String code, String enroll, String name) {
        if (origin.startsWith("http://") && !ConnectCore.isCleartextAllowed(origin)) {
            Toast.makeText(this, "Public hosts must use https://", Toast.LENGTH_LONG).show();
            return;
        }
        String url = ConnectCore.buildViewerUrl(origin, code, enroll);
        if (url.isEmpty()) { Toast.makeText(this, "Could not build viewer URL", Toast.LENGTH_SHORT).show(); return; }
        Intent i = new Intent(this, ViewerActivity.class);
        i.putExtra("url", url); i.putExtra("origin", origin); i.putExtra("name", name == null ? "" : name);
        startActivity(i);
    }
    @Override protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        if (req == REQ_AUTH) {
            authPending = false;
            if (res == RESULT_OK) { unlocked = true; handleIntent(getIntent()); startDiscovery(); }
            else finish();
            return;
        }
        if (req == REQ_QR && res == RESULT_OK && data != null) {
            String raw = data.getStringExtra("qr");
            if (raw != null && !raw.isEmpty()) handleRawLink(raw);
        }
    }
    private void startDiscovery() {
        if (discListener != null) return;
        try {
            WifiManager wm = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
            if (wm != null && mcastLock == null) { mcastLock = wm.createMulticastLock("amni-connect-mdns"); mcastLock.setReferenceCounted(false); mcastLock.acquire(); }
            nsd = (NsdManager) getSystemService(Context.NSD_SERVICE);
            if (nsd == null) return;
            discListener = new NsdManager.DiscoveryListener() {
                @Override public void onDiscoveryStarted(String regType) {}
                @Override public void onServiceFound(NsdServiceInfo info) {
                    if (!info.getServiceType().contains("amni-connect")) return;
                    nsd.resolveService(info, new NsdManager.ResolveListener() {
                        @Override public void onResolveFailed(NsdServiceInfo s, int err) {}
                        @Override public void onServiceResolved(NsdServiceInfo s) {
                            InetAddress host = s.getHost();
                            if (host == null) return;
                            String ip = host.getHostAddress();
                            if (ip == null || ip.contains(":")) return;
                            String origin = "http://" + ip + ":" + s.getPort();
                            String label = s.getServiceName() == null ? ip : s.getServiceName();
                            runOnUiThread(() -> { nearby.put(origin, new Nearby(label, origin, s.getPort())); paintNearby(); });
                        }
                    });
                }
                @Override public void onServiceLost(NsdServiceInfo info) {
                    String name = info.getServiceName();
                    runOnUiThread(() -> { nearby.entrySet().removeIf(e -> e.getValue().name.equals(name)); paintNearby(); });
                }
                @Override public void onDiscoveryStopped(String s) {}
                @Override public void onStartDiscoveryFailed(String s, int e) {}
                @Override public void onStopDiscoveryFailed(String s, int e) {}
            };
            nsd.discoverServices(SRV_TYPE, NsdManager.PROTOCOL_DNS_SD, discListener);
        } catch (Throwable ignored) {}
    }
    private void stopDiscovery() {
        try { if (nsd != null && discListener != null) nsd.stopServiceDiscovery(discListener); } catch (Throwable ignored) {}
        discListener = null;
        try { if (mcastLock != null && mcastLock.isHeld()) mcastLock.release(); } catch (Throwable ignored) {}
    }
}
