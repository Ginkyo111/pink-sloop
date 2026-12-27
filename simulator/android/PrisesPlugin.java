// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

import android.content.ContentResolver;
import android.content.ContentUris;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.media.MediaCodec;
import android.media.MediaCodecInfo;
import android.media.MediaFormat;
import android.media.MediaMuxer;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.MediaStore;
import androidx.core.content.FileProvider;
import com.getcapacitor.JSArray;
import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.ByteBuffer;

/** The recordings kept in the phone's Music (Pink Sloop): listed, looked at, cut, shared (as they are, or lighter in AAC), deleted. */
@CapacitorPlugin(name = "Prises")
public class PrisesPlugin extends Plugin {
    private static final Uri ALL = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI;
    private static final String DIR = Environment.DIRECTORY_MUSIC + "/Pink Sloop";
    private interface Job { JSObject run() throws Exception; }

    private void later(PluginCall call, Job j) {
        new Thread(() -> { try { call.resolve(j.run()); } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); } }, "fm1-prises").start();
    }

    /** a finished WAV into the phone's Music: its Uri (Android 10 and later) */
    static Uri add(Context x, File f, String name) throws Exception {
        ContentResolver c = x.getContentResolver();
        ContentValues v = new ContentValues();
        v.put(MediaStore.Audio.Media.DISPLAY_NAME, name);
        v.put(MediaStore.Audio.Media.MIME_TYPE, "audio/x-wav");
        v.put(MediaStore.Audio.Media.RELATIVE_PATH, DIR);
        v.put(MediaStore.Audio.Media.IS_PENDING, 1);
        Uri u = c.insert(ALL, v);
        try {
            try (InputStream i = new FileInputStream(f); OutputStream w = c.openOutputStream(u)) { copy(i, w); }
            v.clear();
            v.put(MediaStore.Audio.Media.IS_PENDING, 0);
            c.update(u, v, null, null);
            return u;
        } catch (Exception e) { try { c.delete(u, null, null); } catch (Exception z) { /* gone */ } throw e; }
    }

    static void copy(InputStream i, OutputStream o) throws IOException {
        byte[] b = new byte[1 << 16];
        for (int n; (n = i.read(b)) > 0; ) o.write(b, 0, n);
    }

    /** a file of the app's cache, to another app of the person's choice */
    static void send(Plugin p, File f, String type, String title) {
        Context x = p.getContext();
        Uri u = FileProvider.getUriForFile(x, x.getPackageName() + ".fileprovider", f);
        Intent i = new Intent(Intent.ACTION_SEND).setType(type).putExtra(Intent.EXTRA_STREAM, u).putExtra(Intent.EXTRA_SUBJECT, title).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        i.setClipData(android.content.ClipData.newRawUri(title, u));
        x.startActivity(Intent.createChooser(i, title).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
    }
    /** where files to share are made; the ones before are cleared */
    static File out(Context x, String name) {
        File d = new File(x.getCacheDir(), "partage");
        d.mkdirs();
        File[] old = d.listFiles();
        if (old != null) for (File f : old) if (System.currentTimeMillis() - f.lastModified() > 3600000L) f.delete();
        return new File(d, name.replaceAll("[^\\p{L}\\p{N} ._-]", "_"));
    }

    private static Uri uri(PluginCall c) { return ContentUris.withAppendedId(ALL, Long.parseLong(c.getString("id"))); }
    private String name(Uri u) throws Exception {
        try (Cursor c = getContext().getContentResolver().query(u, new String[] {MediaStore.Audio.Media.DISPLAY_NAME, MediaStore.Audio.Media.RELATIVE_PATH}, null, null, null)) {
            if (c == null || !c.moveToFirst() || !String.valueOf(c.getString(1)).startsWith(DIR)) throw new Exception("absente");
            return c.getString(0);
        }
    }

    /** a WAV as Bande writes it: 44 bytes, then stereo 16 bit */
    private static final class Wav implements AutoCloseable {
        final InputStream in;
        final int rate;
        Wav(InputStream i) throws Exception {
            in = new BufferedInputStream(i, 1 << 16);
            byte[] h = new byte[44];
            if (fill(in, h, 44) != 44 || h[0] != 'R' || h[36] != 'd' || h[22] != 2 || h[34] != 16) { in.close(); throw new Exception("format"); }
            rate = h[24] & 255 | (h[25] & 255) << 8 | (h[26] & 255) << 16;
        }
        @Override
        public void close() throws IOException { in.close(); }
    }
    static int fill(InputStream i, byte[] b, int n) throws IOException {
        int k = 0;
        for (int r; k < n && (r = i.read(b, k, n - k)) > 0; ) k += r;
        return k;
    }
    private Wav wav(Uri u) throws Exception { return new Wav(getContext().getContentResolver().openInputStream(u)); }

    /** the newest first: {list: [{id, name, seconds, url}]} */
    @PluginMethod
    public void list(PluginCall call) {
        later(call, () -> {
            JSArray a = new JSArray();
            if (Build.VERSION.SDK_INT >= 29)
                try (Cursor c = getContext().getContentResolver().query(ALL, new String[] {MediaStore.Audio.Media._ID, MediaStore.Audio.Media.DISPLAY_NAME, MediaStore.Audio.Media.SIZE},
                        MediaStore.Audio.Media.RELATIVE_PATH + " LIKE ?", new String[] {DIR + "/%"}, MediaStore.Audio.Media._ID + " DESC")) {
                    while (c != null && c.moveToNext() && a.length() < 60) {
                        if (!String.valueOf(c.getString(1)).toLowerCase(java.util.Locale.ROOT).endsWith(".wav")) continue;
                        a.put(new JSObject().put("id", c.getString(0)).put("name", c.getString(1)).put("seconds", Math.max(0, c.getLong(2) - 44) / 192000.0)
                            .put("url", ContentUris.withAppendedId(ALL, c.getLong(0)).toString()));
                    }
                }
            return new JSObject().put("list", a);
        });
    }

    /** {id, n}: how loud, n times along: {peaks: 0..100, seconds} */
    @PluginMethod
    public void peaks(PluginCall call) {
        later(call, () -> {
            Uri u = uri(call);
            name(u);
            int n = Math.min(400, Math.max(10, call.getInt("n", 160)));
            long size;
            try (android.content.res.AssetFileDescriptor f = getContext().getContentResolver().openAssetFileDescriptor(u, "r")) { size = Math.max(0, f.getLength() - 44); }
            try (Wav w = wav(u)) {
                int[] p = new int[n];
                byte[] b = new byte[1 << 16];
                long at = 0;
                for (int k; (k = fill(w.in, b, b.length)) > 0; at += k)
                    for (int i = 0; i + 1 < k; i += 16) { int j = (int) ((at + i) * n / Math.max(1, size)), v = Math.abs((b[i + 1] << 8) | (b[i] & 255)); if (j < n && v > p[j]) p[j] = v; }
                JSArray a = new JSArray();
                for (int v : p) a.put(v * 100 / 32768);
                return new JSObject().put("peaks", a).put("seconds", size / 4.0 / w.rate);
            }
        });
    }

    /** {id, from, to} in seconds: that part, as a new recording (the first one stays) -> {name} */
    @PluginMethod
    public void cut(PluginCall call) {
        later(call, () -> {
            Uri u = uri(call);
            String was = name(u);
            File f = new File(getContext().getCacheDir(), "coupe.tmp");
            try (Wav w = wav(u); OutputStream o = new FileOutputStream(f)) {
                long from = Math.max(0, Math.round(call.getDouble("from", 0.0) * w.rate)), n = Math.round(call.getDouble("to", 0.0) * w.rate) - from;
                if (n < w.rate / 10) throw new Exception("trop court");
                for (long s = from * 4; s > 0; ) { long k = w.in.skip(s); if (k <= 0) throw new Exception("trop court"); s -= k; }
                o.write(Bande.head(n * 4, w.rate));
                byte[] b = new byte[1 << 16];
                int soft = w.rate / 200;                        // 5 ms of fade at each end: no click
                long at = 0;
                for (int k; at < n && (k = fill(w.in, b, (int) Math.min(b.length, (n - at) * 4))) > 0; at += k / 4) {
                    for (int i = 0; i + 3 < k; i += 4) {
                        long q = at + i / 4, e = Math.min(q, n - 1 - q);
                        if (e < soft) for (int c = i; c < i + 4; c += 2) { int v = (int) (((b[c + 1] << 8) | (b[c] & 255)) * e / soft); b[c] = (byte) v; b[c + 1] = (byte) (v >> 8); }
                    }
                    o.write(b, 0, k);
                }
                if (at < n) throw new Exception("trop court");
            }
            String name = was.replaceAll("(?i)\\.wav$", "").replaceAll(" coupe( \\d+)?$", "") + " coupe " + System.currentTimeMillis() / 1000 % 100000 + ".wav";
            try { add(getContext(), f, name); } finally { f.delete(); }
            return new JSObject().put("name", name);
        });
    }

    @PluginMethod
    public void remove(PluginCall call) {
        later(call, () -> { Uri u = uri(call); name(u); if (getContext().getContentResolver().delete(u, null, null) < 1) throw new Exception("absente"); return new JSObject(); });
    }

    /** {id, light, title, dry}: to another app, as it is (WAV) or light (M4A, AAC 192 kbit/s); (dry: made only, for the trial) -> {bytes} */
    @PluginMethod
    public void share(PluginCall call) {
        later(call, () -> {
            Uri u = uri(call);
            boolean light = call.getBoolean("light", true);
            File f = out(getContext(), name(u).replaceAll("(?i)\\.wav$", "") + (light ? ".m4a" : ".wav"));
            if (light) try (Wav w = wav(u)) { aac(w, f); }
            else try (InputStream i = getContext().getContentResolver().openInputStream(u); OutputStream o = new FileOutputStream(f)) { copy(i, o); }
            if (!call.getBoolean("dry", false)) send(this, f, light ? "audio/mp4" : "audio/x-wav", call.getString("title", "Pink Sloop"));
            return new JSObject().put("bytes", f.length());
        });
    }

    private static void aac(Wav w, File f) throws Exception {
        MediaFormat m = MediaFormat.createAudioFormat(MediaFormat.MIMETYPE_AUDIO_AAC, w.rate, 2);
        m.setInteger(MediaFormat.KEY_BIT_RATE, 192000);
        m.setInteger(MediaFormat.KEY_AAC_PROFILE, MediaCodecInfo.CodecProfileLevel.AACObjectLC);
        m.setInteger(MediaFormat.KEY_MAX_INPUT_SIZE, 16384);
        MediaCodec c = MediaCodec.createEncoderByType(MediaFormat.MIMETYPE_AUDIO_AAC);
        MediaMuxer x = null;
        boolean started = false;
        try {
            c.configure(m, null, null, MediaCodec.CONFIGURE_FLAG_ENCODE);
            c.start();
            x = new MediaMuxer(f.getPath(), MediaMuxer.OutputFormat.MUXER_OUTPUT_MPEG_4);
            MediaCodec.BufferInfo b = new MediaCodec.BufferInfo();
            byte[] pcm = new byte[8192];
            long done = 0;
            int track = -1;
            for (boolean fed = false, over = false; !over; ) {
                if (!fed) {
                    int i = c.dequeueInputBuffer(10000);
                    if (i >= 0) {
                        ByteBuffer q = c.getInputBuffer(i);
                        int k = fill(w.in, pcm, Math.min(pcm.length, q.capacity() / 4 * 4)) / 4 * 4;
                        q.clear();
                        q.put(pcm, 0, k);
                        c.queueInputBuffer(i, 0, k, done * 1000000 / w.rate, k == 0 ? MediaCodec.BUFFER_FLAG_END_OF_STREAM : 0);
                        done += k / 4;
                        fed = k == 0;
                    }
                }
                for (int o; (o = c.dequeueOutputBuffer(b, fed ? 10000 : 0)) != MediaCodec.INFO_TRY_AGAIN_LATER; ) {
                    if (o == MediaCodec.INFO_OUTPUT_FORMAT_CHANGED) { track = x.addTrack(c.getOutputFormat()); x.start(); started = true; continue; }
                    if (o < 0) continue;
                    if (b.size > 0 && track >= 0 && (b.flags & MediaCodec.BUFFER_FLAG_CODEC_CONFIG) == 0) x.writeSampleData(track, c.getOutputBuffer(o), b);
                    c.releaseOutputBuffer(o, false);
                    if ((b.flags & MediaCodec.BUFFER_FLAG_END_OF_STREAM) != 0) { over = true; break; }
                }
            }
            x.stop();
            started = false;
        } finally {
            try { c.stop(); } catch (Exception e) { /* not started */ }
            c.release();
            if (x != null) { if (started) try { x.stop(); } catch (Exception e) { /* nothing in it */ } x.release(); }
        }
    }
}
