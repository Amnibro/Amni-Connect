package com.amni.connect;
import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.PermissionRequest;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;
public class ViewerActivity extends Activity {
    private static final int REQ_MIC = 81;
    private WebView web;
    private LinearLayout errBox;
    private TextView errTxt;
    private String currentUrl = "";
    private boolean landscape = false;
    private PermissionRequest pendingMic = null;
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(Color.parseColor("#0B0D10"));
        web = new WebView(this);
        web.setBackgroundColor(Color.parseColor("#0B0D10"));
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        web.addJavascriptInterface(new Bridge(), "AmniNative");
        web.setWebChromeClient(new WebChromeClient() {
            @Override public void onPermissionRequest(PermissionRequest req) {
                runOnUiThread(() -> {
                    boolean audioOnly = req.getResources().length == 1 && PermissionRequest.RESOURCE_AUDIO_CAPTURE.equals(req.getResources()[0]);
                    if (!audioOnly) { req.deny(); return; }
                    if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) req.grant(req.getResources());
                    else { pendingMic = req; requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, REQ_MIC); }
                });
            }
        });
        web.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest req) {
                Uri u = req.getUrl();
                String scheme = u.getScheme() == null ? "" : u.getScheme().toLowerCase();
                if ("http".equals(scheme) && !ConnectCore.isCleartextAllowed(u.toString())) {
                    Toast.makeText(ViewerActivity.this, "Blocked insecure HTTP to public host", Toast.LENGTH_LONG).show();
                    return true;
                }
                if ("amni-connect".equals(scheme)) return true;
                if (!"http".equals(scheme) && !"https".equals(scheme)) {
                    try { startActivity(new Intent(Intent.ACTION_VIEW, u)); } catch (Exception ignored) {}
                    return true;
                }
                return false;
            }
            @Override public void onReceivedError(WebView v, WebResourceRequest req, WebResourceError err) {
                if (req.isForMainFrame()) runOnUiThread(() -> showErr("Cannot reach host (" + err.getDescription() + "). Check Wi-Fi, Tailscale, or tunnel status."));
            }
            @Override public void onPageFinished(WebView v, String url) { runOnUiThread(() -> errBox.setVisibility(View.GONE)); }
        });
        root.addView(web, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        errBox = new LinearLayout(this);
        errBox.setOrientation(LinearLayout.VERTICAL);
        errBox.setGravity(Gravity.CENTER);
        errBox.setBackgroundColor(Color.parseColor("#EE0B0D10"));
        errBox.setPadding(64, 64, 64, 64);
        errBox.setVisibility(View.GONE);
        errTxt = new TextView(this);
        errTxt.setTextColor(Color.parseColor("#EDEFF2"));
        errTxt.setTextSize(15f);
        errTxt.setGravity(Gravity.CENTER);
        errBox.addView(errTxt);
        Button retry = new Button(this); retry.setText("Retry"); retry.setOnClickListener(v -> { errBox.setVisibility(View.GONE); web.loadUrl(currentUrl); });
        Button back = new Button(this); back.setText("Back to Computers"); back.setOnClickListener(v -> finish());
        errBox.addView(retry); errBox.addView(back);
        root.addView(errBox, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        setContentView(root);
        hideBars();
        currentUrl = getIntent().getStringExtra("url");
        if (currentUrl == null || currentUrl.isEmpty()) { finish(); return; }
        web.loadUrl(currentUrl);
    }
    private void showErr(String msg) { errTxt.setText(msg); errBox.setVisibility(View.VISIBLE); }
    private void hideBars() {
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }
    @Override public void onWindowFocusChanged(boolean hasFocus) { super.onWindowFocusChanged(hasFocus); if (hasFocus) hideBars(); }
    @Override public void onRequestPermissionsResult(int req, String[] p, int[] g) {
        if (req == REQ_MIC && pendingMic != null) {
            if (g.length > 0 && g[0] == PackageManager.PERMISSION_GRANTED) pendingMic.grant(pendingMic.getResources());
            else pendingMic.deny();
            pendingMic = null;
        }
    }
    @Override protected void onDestroy() { if (web != null) { web.destroy(); web = null; } super.onDestroy(); }
    private final class Bridge {
        @JavascriptInterface public void closeViewer(String unused) { runOnUiThread(() -> finish()); }
        @JavascriptInterface public void toggleOrientation(String unused) {
            runOnUiThread(() -> { landscape = !landscape; setRequestedOrientation(landscape ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE : ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED); });
        }
        @JavascriptInterface public void setKeepAwake(boolean on) {
            runOnUiThread(() -> { if (on) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); });
        }
        @JavascriptInterface public void onSessionState(String st) {}
    }
}
