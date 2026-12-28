// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.hardware.usb.UsbDevice;
import android.hardware.usb.UsbManager;
import android.net.Uri;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Environment;
import android.provider.MediaStore;
import android.provider.Settings;
import android.util.Base64;
import android.util.Log;
import com.getcapacitor.JSArray;
import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.Locale;

/** The phone itself: its battery, its USB (and the OTG switch some makers add), its settings' pages, and the backups' files. */
@CapacitorPlugin(name = "Tel")
public class TelPlugin extends Plugin {
    /** ColorOS (OPPO, realme, OnePlus) keeps its OTG switch here, 1 or 0, and lets an app read it */
    private static final String OTG = "persist.sys.oplus.otg_support";
    private static final String[] SWITCH = {"oppo", "realme", "oneplus", "vivo", "iqoo"};
    private static final String[] PAGES = {"com.android.settings", "com.oplus.wirelesssettings", "com.coloros.wirelesssettings", "com.oplus.settings", "com.vivo.settings"};

    private static int otg(Context c) {
        try {
            String v = Settings.Global.getString(c.getContentResolver(), OTG);
            if (v != null) { v = v.trim().toLowerCase(Locale.ROOT); if (v.equals("1") || v.equals("true")) return 1; if (v.equals("0") || v.equals("false")) return 0; }
        } catch (Exception e) { /* not told */ }
        return -1;
    }

    private static boolean maker() {
        String m = (Build.MANUFACTURER + " " + Build.BRAND).toLowerCase(Locale.ROOT);
        for (String s : SWITCH) if (m.contains(s)) return true;
        return false;
    }

    /** {battery 0..100, charging, host, otg: 1 on, 0 off, -1 not told, maker: has such a switch as a rule, usb: names} */
    @PluginMethod
    public void state(PluginCall call) {
        Context c = getContext();
        Intent b = c.registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
        int level = b == null ? -1 : b.getIntExtra(BatteryManager.EXTRA_LEVEL, -1), scale = b == null ? 100 : b.getIntExtra(BatteryManager.EXTRA_SCALE, 100);
        JSArray usb = new JSArray();
        try {
            for (UsbDevice d : ((UsbManager) c.getSystemService(Context.USB_SERVICE)).getDeviceList().values()) usb.put(String.valueOf(d.getProductName()));
        } catch (Exception e) { /* no USB host */ }
        call.resolve(new JSObject().put("battery", level < 0 ? -1 : level * 100 / Math.max(1, scale)).put("charging", b != null && b.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0)
            .put("host", c.getPackageManager().hasSystemFeature(PackageManager.FEATURE_USB_HOST)).put("otg", otg(c)).put("maker", maker()).put("usb", usb)
            .put("v", 3).put("corner", corner()).put("saver", ((android.os.PowerManager) c.getSystemService(Context.POWER_SERVICE)).isPowerSaveMode()).put("phone", Build.MANUFACTURER + " " + Build.MODEL).put("android", Build.VERSION.RELEASE));
    }

    /** the settings' own OTG page, if there is one that another app may open */
    private Intent otgPage() {
        PackageManager m = getContext().getPackageManager();
        for (String p : PAGES) {
            try {
                ActivityInfo[] all = m.getPackageInfo(p, PackageManager.GET_ACTIVITIES).activities;
                if (all != null) for (ActivityInfo a : all)
                    if (a.exported && a.enabled && a.permission == null && a.name.toLowerCase(Locale.ROOT).contains("otg")) return new Intent().setClassName(p, a.name);
            } catch (Exception e) { /* not here */ }
        }
        return null;
    }

    private boolean open(Intent i) {
        if (i == null) return false;
        try { getContext().startActivity(i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); return true; } catch (Exception e) { Log.w("PinkSloop", "settings: " + e); return false; }
    }

    /** {what: "otg" | "bluetooth" | "app" | "release"} -> {exact: the very page} */
    @PluginMethod
    public void open(PluginCall call) {
        boolean exact = false;
        String w = String.valueOf(call.getString("what"));
        if (w.equals("bluetooth")) exact = open(new Intent(Settings.ACTION_BLUETOOTH_SETTINGS));
        else if (w.equals("app")) exact = open(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:" + getContext().getPackageName())));
        else if (w.equals("release")) exact = open(new Intent(Intent.ACTION_VIEW, Uri.parse("https://github.com/Ginkyo111/pink-sloop/releases")));
        else exact = open(otgPage());
        if (!exact && !open(new Intent(Settings.ACTION_SETTINGS))) { call.reject("reglages"); return; }
        call.resolve(new JSObject().put("exact", exact));
    }

    /** how round the screen's corners are, in the page's pixels; -1: not told */
    private double corner() {
        int r = -1;
        try {
            if (Build.VERSION.SDK_INT >= 31) {
                android.view.WindowInsets w = getActivity().getWindow().getDecorView().getRootWindowInsets();
                if (w != null) for (int p = 0; p < 4; p++) { android.view.RoundedCorner c = w.getRoundedCorner(p); if (c != null) r = Math.max(r, c.getRadius()); }
            }
            if (r <= 0) for (String n : new String[] {"rounded_corner_radius", "rounded_corner_radius_top", "rounded_corner_radius_bottom"}) {
                int id = getContext().getResources().getIdentifier(n, "dimen", "android");
                if (id != 0) r = Math.max(r, getContext().getResources().getDimensionPixelSize(id));
            }
        } catch (Exception e) { Log.w("PinkSloop", "corners: " + e); }
        return r < 0 ? -1 : r / (double) getContext().getResources().getDisplayMetrics().density;
    }

    private File dir() { File d = new File(getContext().getFilesDir(), "sauvegardes"); d.mkdirs(); return d; }

    /** {name, data}: kept in the app (the newest ten), and a copy in the phone's Downloads, which outlives the app -> {shared} */
    @PluginMethod
    public void save(PluginCall call) {
        new Thread(() -> {
            try {
                String name = String.valueOf(call.getString("name")), data = call.getString("data");
                if (!name.matches("[\\p{L}\\p{N} ._-]{1,80}\\.json") || name.startsWith(".") || data == null || data.isEmpty()) throw new Exception("nom");
                byte[] b = data.getBytes(StandardCharsets.UTF_8);
                File f = new File(dir(), name), t = new File(getContext().getCacheDir(), "s.tmp");
                try (FileOutputStream o = new FileOutputStream(t)) { o.write(b); o.getFD().sync(); }
                if (t.length() != b.length || !t.renameTo(f)) throw new Exception("ecriture");
                File[] all = files();
                int own = 0;                                    // the newest ten of those without a name (the page tells which have one)
                String keep = " " + call.getString("keep", "").replace("\n", " \n ") + " ";
                for (File g : all) if (!keep.contains(" " + g.getName() + " ") && ++own > 10) g.delete();
                boolean shared = false;
                if (Build.VERSION.SDK_INT >= 29 && !call.getBoolean("quiet", false)) try {
                    ContentResolver r = getContext().getContentResolver();
                    ContentValues v = new ContentValues();
                    v.put(MediaStore.Downloads.DISPLAY_NAME, name);
                    v.put(MediaStore.Downloads.MIME_TYPE, "application/json");
                    v.put(MediaStore.Downloads.RELATIVE_PATH, Environment.DIRECTORY_DOWNLOADS + "/Pink Sloop");
                    Uri u = r.insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, v);
                    try (OutputStream o = r.openOutputStream(u)) { o.write(b); }
                    shared = true;
                } catch (Exception e) { Log.w("PinkSloop", "downloads: " + e); }
                call.resolve(new JSObject().put("shared", shared));
            } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); }
        }).start();
    }

    private static String text(File f) throws Exception {
        try (InputStream in = new FileInputStream(f)) {
            byte[] b = new byte[(int) f.length()];
            return new String(b, 0, PrisesPlugin.fill(in, b, b.length), StandardCharsets.UTF_8);
        }
    }

    private File[] files() {
        File[] all = dir().listFiles((d, n) -> n.endsWith(".json"));
        if (all == null) return new File[0];
        Arrays.sort(all, (a, b) -> Long.compare(b.lastModified(), a.lastModified()));
        return all;
    }

    @PluginMethod
    public void remove(PluginCall call) {
        for (File f : files()) if (f.getName().equals(call.getString("name"))) { if (f.delete()) call.resolve(); else call.reject("absente"); return; }
        call.reject("absente");
    }

    /** {ground}: the colour behind the page; {stay}: the screen kept on, or left to go out; {turn}: "auto" as the phone is held, "portrait", "paysage" */
    @PluginMethod
    public void power(PluginCall call) {
        Boolean stay = call.getBoolean("stay");
        String turn = call.getString("turn"), ground = call.getString("ground");
        getActivity().runOnUiThread(() -> {
            if (ground != null) try { MainActivity.ground(getActivity(), getBridge().getWebView(), android.graphics.Color.parseColor(ground)); } catch (IllegalArgumentException e) { /* no colour */ }
            if (stay != null) { if (stay) getActivity().getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); else getActivity().getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); }
            if (turn != null) getActivity().setRequestedOrientation(turn.equals("portrait") ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_PORTRAIT : turn.equals("paysage") ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE : ActivityInfo.SCREEN_ORIENTATION_FULL_USER);
            call.resolve();
        });
    }

    /** {text}: the names and notes given to the backups, one JSON; without text: read -> {text} */
    @PluginMethod
    public void notes(PluginCall call) {
        File f = new File(getContext().getFilesDir(), "notes.json"), t = new File(getContext().getFilesDir(), "notes.tmp");
        try {
            String s = call.getString("text");
            if (s != null) {
                try (FileOutputStream o = new FileOutputStream(t)) { o.write(s.getBytes(StandardCharsets.UTF_8)); o.getFD().sync(); }
                if (!t.renameTo(f)) throw new Exception("ecriture");
            }
            call.resolve(new JSObject().put("text", f.exists() ? text(f) : "{}"));
        } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); }
    }

    /** {text}, or {file: its name, data: text or b64: bytes, type}: to another app */
    @PluginMethod
    public void share(PluginCall call) {
        try {
            String title = call.getString("title", "Pink Sloop"), data = call.getString("data"), b64 = call.getString("b64");
            if (data != null || b64 != null) {
                File f = PrisesPlugin.out(getContext(), call.getString("file", "FM-1.json"));
                try (FileOutputStream o = new FileOutputStream(f)) { o.write(b64 != null ? Base64.decode(b64, Base64.DEFAULT) : data.getBytes(StandardCharsets.UTF_8)); }
                if (!call.getBoolean("dry", false)) PrisesPlugin.send(this, f, call.getString("type", "application/json"), title);
            } else if (!call.getBoolean("dry", false))
                getContext().startActivity(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_SUBJECT, title).putExtra(Intent.EXTRA_TEXT, call.getString("text", "")), title)
                    .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
            call.resolve();
        } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); }
    }

    /** a film made by the page, in pieces: {op: "start"}, {op: "add", data: base64}…, {op: "end", file, type, title}: kept in the phone's Movies, then to another app -> {kept} */
    @PluginMethod
    public void film(PluginCall call) {
        new Thread(() -> {
            try {
                File t = new File(getContext().getCacheDir(), "film.tmp");
                String op = call.getString("op", "");
                if (op.equals("start")) { if (t.exists() && !t.delete()) throw new Exception("ecriture"); }
                else if (op.equals("add")) {
                    try (FileOutputStream o = new FileOutputStream(t, true)) { o.write(Base64.decode(call.getString("data", ""), Base64.DEFAULT)); }
                } else {
                    File f = PrisesPlugin.out(getContext(), call.getString("file", "Pink Sloop.mp4"));
                    if (t.length() < 1000 || f.exists() && !f.delete() || !t.renameTo(f)) throw new Exception("ecriture");
                    boolean kept = false;
                    if (Build.VERSION.SDK_INT >= 29) try {
                        ContentResolver r = getContext().getContentResolver();
                        ContentValues v = new ContentValues();
                        v.put(MediaStore.Video.Media.DISPLAY_NAME, f.getName());
                        v.put(MediaStore.Video.Media.MIME_TYPE, call.getString("type", "video/mp4"));
                        v.put(MediaStore.Video.Media.RELATIVE_PATH, Environment.DIRECTORY_MOVIES + "/Pink Sloop");
                        Uri u = r.insert(MediaStore.Video.Media.EXTERNAL_CONTENT_URI, v);
                        try (InputStream i = new FileInputStream(f); OutputStream o = r.openOutputStream(u)) { PrisesPlugin.copy(i, o); }
                        kept = true;
                    } catch (Exception e) { Log.w("PinkSloop", "movies: " + e); }
                    if (!call.getBoolean("dry", false)) PrisesPlugin.send(this, f, call.getString("type", "video/mp4"), call.getString("title", "Pink Sloop"));
                    call.resolve(new JSObject().put("kept", kept).put("size", f.length()));
                    return;
                }
                call.resolve();
            } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); }
        }, "fm1-film").start();
    }

    /** the sound of a film in AAC, by the phone's own encoder: after film's "start" and "add" (stereo 16 bit), {rate} -> {csd, data: base64, sizes: of each piece, 1024 samples} */
    @PluginMethod
    public void aac(PluginCall call) {
        new Thread(() -> {
            File t = new File(getContext().getCacheDir(), "film.tmp");
            android.media.MediaCodec c = null;
            try (InputStream in = new java.io.BufferedInputStream(new FileInputStream(t), 1 << 16)) {
                int rate = call.getInt("rate", 44100);
                android.media.MediaFormat f = android.media.MediaFormat.createAudioFormat("audio/mp4a-latm", rate, 2);
                f.setInteger(android.media.MediaFormat.KEY_AAC_PROFILE, android.media.MediaCodecInfo.CodecProfileLevel.AACObjectLC);
                f.setInteger(android.media.MediaFormat.KEY_BIT_RATE, 192000);
                f.setInteger(android.media.MediaFormat.KEY_MAX_INPUT_SIZE, 16384);
                c = android.media.MediaCodec.createEncoderByType("audio/mp4a-latm");
                c.configure(f, null, null, android.media.MediaCodec.CONFIGURE_FLAG_ENCODE);
                c.start();
                java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream();
                JSArray sizes = new JSArray();
                String csd = null;
                android.media.MediaCodec.BufferInfo i = new android.media.MediaCodec.BufferInfo();
                long at = 0, end = System.currentTimeMillis() + 60000;
                for (boolean fed = false; ; ) {
                    if (System.currentTimeMillis() > end) throw new Exception("trop long");
                    if (!fed) {
                        int k = c.dequeueInputBuffer(2000);
                        if (k >= 0) {
                            java.nio.ByteBuffer q = c.getInputBuffer(k);
                            byte[] b = new byte[Math.min(q.remaining(), 8192) & ~3];
                            int n = PrisesPlugin.fill(in, b, b.length) & ~3;
                            q.put(b, 0, n);
                            fed = n == 0;
                            c.queueInputBuffer(k, 0, n, at * 1000000L / rate, fed ? android.media.MediaCodec.BUFFER_FLAG_END_OF_STREAM : 0);
                            at += n / 4;
                        }
                    }
                    int k = c.dequeueOutputBuffer(i, fed ? 10000 : 0);
                    if (k < 0) continue;
                    if (i.size > 0) {
                        byte[] b = new byte[i.size];
                        java.nio.ByteBuffer q = c.getOutputBuffer(k);
                        q.position(i.offset);
                        q.get(b);
                        if ((i.flags & android.media.MediaCodec.BUFFER_FLAG_CODEC_CONFIG) != 0) csd = Base64.encodeToString(b, Base64.NO_WRAP);
                        else { o.write(b); sizes.put(b.length); }
                    }
                    c.releaseOutputBuffer(k, false);
                    if ((i.flags & android.media.MediaCodec.BUFFER_FLAG_END_OF_STREAM) != 0) break;
                }
                if (csd == null) throw new Exception("codec");
                call.resolve(new JSObject().put("csd", csd).put("data", Base64.encodeToString(o.toByteArray(), Base64.NO_WRAP)).put("sizes", sizes));
            } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); }
            finally { if (c != null) try { c.release(); } catch (Exception e) { /* done */ } if (!t.delete()) Log.w("PinkSloop", "film.tmp stays"); }
        }, "fm1-aac").start();
    }

    @PluginMethod
    public void clip(PluginCall call) {
        ((android.content.ClipboardManager) getContext().getSystemService(Context.CLIPBOARD_SERVICE)).setPrimaryClip(android.content.ClipData.newPlainText("Pink Sloop", call.getString("text", "")));
        call.resolve();
    }

    /** this app's own last warnings (an app reads no other's) -> {text} */
    @PluginMethod
    public void log(PluginCall call) {
        new Thread(() -> {
            StringBuilder s = new StringBuilder();
            try {
                Process p = Runtime.getRuntime().exec(new String[] {"logcat", "-d", "-v", "time", "-t", "400", "PinkSloop:V", "AndroidRuntime:E", "*:S"});
                try (InputStream in = p.getInputStream()) { byte[] b = new byte[8192]; for (int n; (n = in.read(b)) > 0; ) s.append(new String(b, 0, n, StandardCharsets.UTF_8)); }
            } catch (Exception e) { s.append(e); }
            call.resolve(new JSObject().put("text", s.substring(Math.max(0, s.length() - 3000))));
        }).start();
    }

    /** the newest first */
    @PluginMethod
    public void saves(PluginCall call) {
        JSArray a = new JSArray();
        for (File f : files()) a.put(f.getName());
        call.resolve(new JSObject().put("names", a));
    }

    @PluginMethod
    public void read(PluginCall call) {
        String want = call.getString("name");
        for (File f : files()) if (f.getName().equals(want)) {
            try {
                call.resolve(new JSObject().put("data", text(f)));
            } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); }
            return;
        }
        call.reject("absente");
    }
}
