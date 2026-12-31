// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

import android.content.Context;
import android.content.SharedPreferences;
import android.util.Base64;
import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * What the page cannot do by itself: fetch a file of the project's GitHub releases (checked against its SHA-256) and keep
 * the newer pages of the simulator. Pages that fail to start twice are dropped for those inside the app.
 */
@CapacitorPlugin(name = "Maj")
public class MajPlugin extends Plugin {
    static final int API = 2;                               // raise when a page needs something new of this file: www-<API>.zip
    static final String FROM = "https://github.com/Ginkyo111/pink-sloop/releases/download/";
    static final int MAX = 40 * 1024 * 1024;
    static volatile boolean busy;                           // the FM-1 is being written: Back does nothing

    static SharedPreferences prefs(Context c) { return c.getSharedPreferences("maj", Context.MODE_PRIVATE); }
    static File dir(Context c, int n) { return new File(c.getFilesDir(), "www-" + n); }

    static int bundled(Context c) {
        try { return c.getPackageManager().getPackageInfo(c.getPackageName(), 0).versionCode; } catch (Exception e) { return 0; }
    }

    /** At start: the folder of the newer pages, or null for those inside the app. */
    static String choose(Context c) {
        SharedPreferences p = prefs(c);
        int web = p.getInt("web", 0), tries = p.getInt("tries", 0);
        if (web == 0) return null;
        if (web <= bundled(c) || !new File(dir(c, web), "index.html").isFile() || tries >= 2) {
            SharedPreferences.Editor e = p.edit().putInt("web", 0).putInt("tries", 0);
            if (tries >= 2) e.putInt("bad", web);
            e.commit();
            wipe(dir(c, web));
            return null;
        }
        p.edit().putInt("tries", tries + 1).commit();
        return dir(c, web).getPath();
    }

    static void wipe(File f) {
        File[] in = f.listFiles();
        if (in != null) for (File g : in) wipe(g);
        f.delete();
    }

    private byte[] download(String url, String sha) throws Exception {
        if (url == null || !url.startsWith(FROM) || url.contains("..")) throw new IOException("adresse refusee");
        if (sha == null || !sha.matches("[0-9a-f]{64}")) throw new IOException("empreinte absente");
        HttpURLConnection h = (HttpURLConnection) new URL(url).openConnection();      // (https to https redirects are followed)
        h.setConnectTimeout(15000);
        h.setReadTimeout(20000);
        h.setRequestProperty("User-Agent", "PinkSloop");
        try (InputStream in = h.getInputStream(); ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] b = new byte[65536];
            for (int n; (n = in.read(b)) > 0; ) {
                out.write(b, 0, n);
                if (out.size() > MAX) throw new IOException("fichier trop gros");
            }
            byte[] all = out.toByteArray();
            StringBuilder x = new StringBuilder();
            for (byte v : MessageDigest.getInstance("SHA-256").digest(all)) x.append(String.format("%02x", v & 255));
            if (!x.toString().equals(sha)) throw new IOException("fichier abime");
            return all;
        } finally {
            h.disconnect();
        }
    }

    @PluginMethod
    public void info(PluginCall call) {
        JSObject r = new JSObject();
        SharedPreferences p = prefs(getContext());
        int b = bundled(getContext());
        r.put("api", API).put("bundled", b).put("web", Math.max(b, p.getInt("web", 0))).put("bad", p.getInt("bad", 0));
        call.resolve(r);
    }

    /** {url, sha256} -> {data: base64} */
    @PluginMethod
    public void get(PluginCall call) {
        new Thread(() -> {
            try {
                call.resolve(new JSObject().put("data", Base64.encodeToString(download(call.getString("url"), call.getString("sha256")), Base64.NO_WRAP)));
            } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); }
        }).start();
    }

    /** {url, sha256, version}: the newer pages, unpacked beside the others; used at the next start, or by apply */
    @PluginMethod
    public void install(PluginCall call) {
        new Thread(() -> {
            Context c = getContext();
            int n = call.getInt("version", 0);
            File tmp = new File(c.getFilesDir(), "www-tmp");
            try {
                if (n <= bundled(c)) throw new IOException("version");
                byte[] zip = download(call.getString("url"), call.getString("sha256"));
                wipe(tmp);
                String root = tmp.getCanonicalPath() + File.separator;
                try (ZipInputStream z = new ZipInputStream(new ByteArrayInputStream(zip))) {
                    byte[] b = new byte[65536];
                    for (ZipEntry e; (e = z.getNextEntry()) != null; ) {
                        File f = new File(tmp, e.getName());
                        if (!f.getCanonicalPath().startsWith(root)) throw new IOException("archive");
                        if (e.isDirectory()) continue;
                        f.getParentFile().mkdirs();
                        try (FileOutputStream o = new FileOutputStream(f)) { for (int k; (k = z.read(b)) > 0; ) o.write(b, 0, k); }
                    }
                }
                if (!new File(tmp, "index.html").isFile()) throw new IOException("archive");
                File to = dir(c, n);
                wipe(to);
                if (!tmp.renameTo(to)) throw new IOException("stockage");
                prefs(c).edit().putInt("old", prefs(c).getInt("web", 0)).putInt("web", n).putInt("tries", 0).commit();
                call.resolve();
            } catch (Exception e) {
                wipe(tmp);
                call.reject(String.valueOf(e.getMessage()));
            }
        }).start();
    }

    /** the newer pages now */
    @PluginMethod
    public void apply(PluginCall call) {
        String to = busy ? null : choose(getContext());
        call.resolve();
        if (to != null) getActivity().runOnUiThread(() -> getBridge().setServerBasePath(to));
    }

    /** the page has started: it is a good one */
    @PluginMethod
    public void ok(PluginCall call) {
        SharedPreferences p = prefs(getContext());
        int old = p.getInt("old", 0);
        if (old != 0 && old != p.getInt("web", 0)) wipe(dir(getContext(), old));
        p.edit().putInt("tries", 0).putInt("old", 0).apply();
        call.resolve();
    }

    @PluginMethod
    public void busy(PluginCall call) {
        busy = Boolean.TRUE.equals(call.getBoolean("on", false));
        call.resolve();
    }
}
