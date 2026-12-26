package com.amni.connect;
import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.graphics.ImageFormat;
import android.graphics.SurfaceTexture;
import android.hardware.camera2.CameraCaptureSession;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraDevice;
import android.hardware.camera2.CameraManager;
import android.hardware.camera2.CaptureRequest;
import android.hardware.camera2.params.StreamConfigurationMap;
import android.media.Image;
import android.media.ImageReader;
import android.os.Bundle;
import android.os.Handler;
import android.os.HandlerThread;
import android.util.Size;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.Surface;
import android.view.TextureView;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.widget.Toast;
import com.google.zxing.BinaryBitmap;
import com.google.zxing.MultiFormatReader;
import com.google.zxing.NotFoundException;
import com.google.zxing.PlanarYUVLuminanceSource;
import com.google.zxing.Result;
import com.google.zxing.common.HybridBinarizer;
import java.nio.ByteBuffer;
import java.util.Arrays;
public class QrScanActivity extends Activity {
    private static final int REQ_CAM = 71;
    private TextureView preview;
    private CameraDevice camera;
    private CameraCaptureSession session;
    private ImageReader reader;
    private HandlerThread bgThread;
    private Handler bgHandler;
    private final MultiFormatReader qr = new MultiFormatReader();
    private volatile boolean done = false;
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(Color.BLACK);
        preview = new TextureView(this);
        root.addView(preview, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        TextView hint = new TextView(this);
        hint.setText("Point camera at the Amni-Connect QR code");
        hint.setTextColor(Color.WHITE);
        hint.setBackgroundColor(Color.parseColor("#AA0B0D10"));
        hint.setPadding(36, 20, 36, 20);
        hint.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        FrameLayout.LayoutParams hp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        hp.topMargin = 72;
        root.addView(hint, hp);
        Button cancel = new Button(this);
        cancel.setText("Cancel");
        cancel.setAllCaps(false);
        cancel.setOnClickListener(v -> finish());
        FrameLayout.LayoutParams cp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        cp.bottomMargin = 64;
        root.addView(cancel, cp);
        setContentView(root);
        if (checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED) requestPermissions(new String[]{Manifest.permission.CAMERA}, REQ_CAM);
    }
    @Override protected void onResume() {
        super.onResume();
        if (checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED) return;
        startBg();
        if (preview.isAvailable()) openCam();
        else preview.setSurfaceTextureListener(new TextureView.SurfaceTextureListener() {
            @Override public void onSurfaceTextureAvailable(SurfaceTexture st, int w, int h) { openCam(); }
            @Override public void onSurfaceTextureSizeChanged(SurfaceTexture st, int w, int h) {}
            @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture st) { return true; }
            @Override public void onSurfaceTextureUpdated(SurfaceTexture st) {}
        });
    }
    @Override protected void onPause() { closeCam(); stopBg(); super.onPause(); }
    @Override public void onRequestPermissionsResult(int req, String[] p, int[] g) {
        if (req == REQ_CAM && g.length > 0 && g[0] == PackageManager.PERMISSION_GRANTED) { startBg(); if (preview.isAvailable()) openCam(); }
        else { Toast.makeText(this, "Camera permission is needed to scan QR codes", Toast.LENGTH_LONG).show(); finish(); }
    }
    private void startBg() { bgThread = new HandlerThread("ac-qr"); bgThread.start(); bgHandler = new Handler(bgThread.getLooper()); }
    private void stopBg() { if (bgThread != null) { bgThread.quitSafely(); try { bgThread.join(); } catch (InterruptedException ignored) {} bgThread = null; bgHandler = null; } }
    private void openCam() {
        try {
            CameraManager cm = (CameraManager) getSystemService(CAMERA_SERVICE);
            String id = null;
            for (String cid : cm.getCameraIdList()) {
                CameraCharacteristics cc = cm.getCameraCharacteristics(cid);
                Integer facing = cc.get(CameraCharacteristics.LENS_FACING);
                if (facing != null && facing == CameraCharacteristics.LENS_FACING_BACK) { id = cid; break; }
            }
            if (id == null && cm.getCameraIdList().length > 0) id = cm.getCameraIdList()[0];
            if (id == null) { Toast.makeText(this, "No camera found", Toast.LENGTH_SHORT).show(); finish(); return; }
            CameraCharacteristics cc = cm.getCameraCharacteristics(id);
            StreamConfigurationMap map = cc.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);
            Size sz = new Size(640, 480);
            if (map != null) {
                for (Size s : map.getOutputSizes(ImageFormat.YUV_420_888)) {
                    if (s.getWidth() >= 640 && s.getWidth() <= 1280 && s.getHeight() <= 960) { sz = s; break; }
                }
            }
            reader = ImageReader.newInstance(sz.getWidth(), sz.getHeight(), ImageFormat.YUV_420_888, 2);
            reader.setOnImageAvailableListener(this::onImage, bgHandler);
            final Size pick = sz;
            cm.openCamera(id, new CameraDevice.StateCallback() {
                @Override public void onOpened(CameraDevice dev) {
                    camera = dev;
                    try {
                        SurfaceTexture st = preview.getSurfaceTexture();
                        st.setDefaultBufferSize(pick.getWidth(), pick.getHeight());
                        Surface ps = new Surface(st), rs = reader.getSurface();
                        CaptureRequest.Builder req = dev.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);
                        req.addTarget(ps); req.addTarget(rs);
                        req.set(CaptureRequest.CONTROL_AF_MODE, CaptureRequest.CONTROL_AF_MODE_CONTINUOUS_PICTURE);
                        dev.createCaptureSession(Arrays.asList(ps, rs), new CameraCaptureSession.StateCallback() {
                            @Override public void onConfigured(CameraCaptureSession s) {
                                session = s;
                                try { s.setRepeatingRequest(req.build(), null, bgHandler); } catch (Exception ignored) {}
                            }
                            @Override public void onConfigureFailed(CameraCaptureSession s) {}
                        }, bgHandler);
                    } catch (Exception ignored) {}
                }
                @Override public void onDisconnected(CameraDevice dev) { dev.close(); }
                @Override public void onError(CameraDevice dev, int e) { dev.close(); }
            }, bgHandler);
        } catch (SecurityException se) { finish(); } catch (Exception e) { Toast.makeText(this, "Camera failed: " + e.getMessage(), Toast.LENGTH_LONG).show(); finish(); }
    }
    private void onImage(ImageReader r) {
        Image img = r.acquireLatestImage();
        if (img == null) return;
        try {
            if (done) return;
            Image.Plane y = img.getPlanes()[0];
            ByteBuffer buf = y.getBuffer();
            int w = img.getWidth(), h = img.getHeight(), rowStride = y.getRowStride();
            byte[] data = new byte[w * h];
            if (rowStride == w) buf.get(data, 0, Math.min(data.length, buf.remaining()));
            else {
                for (int row = 0; row < h; row++) {
                    buf.position(row * rowStride);
                    buf.get(data, row * w, Math.min(w, buf.remaining()));
                }
            }
            Result res = qr.decode(new BinaryBitmap(new HybridBinarizer(new PlanarYUVLuminanceSource(data, w, h, 0, 0, w, h, false))));
            if (res != null && res.getText() != null && !res.getText().isEmpty()) {
                done = true;
                Intent out = new Intent().putExtra("qr", res.getText());
                runOnUiThread(() -> { setResult(RESULT_OK, out); finish(); });
            }
        } catch (NotFoundException ignored) {
        } catch (Exception ignored) {
        } finally { img.close(); }
    }
    private void closeCam() {
        try { if (session != null) session.close(); } catch (Exception ignored) {} session = null;
        try { if (camera != null) camera.close(); } catch (Exception ignored) {} camera = null;
        try { if (reader != null) reader.close(); } catch (Exception ignored) {} reader = null;
    }
}
