package io.github.ginkyo111.fakefm1;

import android.media.midi.MidiDeviceService;
import android.media.midi.MidiReceiver;
import android.util.Log;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.util.Arrays;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.TimeUnit;

/** An FM-1 for the trial: it answers the handshake, asks for the image as the machine and its loader do, and compares it. */
public class Fake extends MidiDeviceService {
    static final byte[] HS = b(0xF0, 0, 0x32, 0x45, 0, 0, 0, 0x40, 0x7F, 0xF7), UP = b(0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7);
    final LinkedBlockingQueue<byte[]> answers = new LinkedBlockingQueue<>();
    final ByteArrayOutputStream in = new ByteArrayOutputStream();
    volatile String id = "FM-1_900";
    volatile boolean away, serving;
    byte[] want;

    static byte[] b(int... v) { byte[] r = new byte[v.length]; for (int i = 0; i < r.length; i++) r[i] = (byte) v[i]; return r; }
    static void log(String s) { Log.i("FAKEFM1", s); }

    final MidiReceiver rx = new MidiReceiver() {
        @Override public void onSend(byte[] m, int off, int n, long t) {
            for (int i = off; i < off + n; i++) {
                int v = m[i] & 255;
                if (v == 0xF0) in.reset();
                in.write(v);
                if (v == 0xF7) { got(in.toByteArray()); in.reset(); }
            }
        }
    };

    @Override public MidiReceiver[] onGetInputPortReceivers() { return new MidiReceiver[] {rx}; }

    void got(byte[] m) {
        if (away) return;
        if (Arrays.equals(m, HS)) { log("handshake -> " + id); identity(); }
        else if (Arrays.equals(m, UP)) { if (!serving) { serving = true; new Thread(this::update).start(); } }
        else if (m.length > 6 && m[1] == 0x7D && m[4] == 78) mirror(m[5], m[6]);
        else if (m.length > 20) answers.add(unpack(m));
    }

    /** the live picture: messages of the firmware's own (mirror.c), recorded, at the pace of the machine */
    volatile int show;
    void raw(byte[] a, int from, int n) { try { getOutputPortReceivers()[0].send(a, from, n); } catch (Exception e) { log("send " + e); } }
    void mirror(int op, int v) {
        if (op == 3) { log("quiet " + v); return; }
        raw(b(0xF0, 0x7D, 0x46, 0x4C, 78, 0xF7), 0, 6);
        if (op == 1) return;
        int me = ++show;
        if (op == 2) new Thread(() -> {
            try (InputStream f = getAssets().open("mirror.bin")) {
                ByteArrayOutputStream o = new ByteArrayOutputStream();
                byte[] t = new byte[65536];
                for (int n; (n = f.read(t)) > 0; ) o.write(t, 0, n);
                byte[] all = o.toByteArray();
                for (int i = 0, from = 0, sent = 0; i < all.length && show == me && !away; i++) if (all[i] == (byte) 0xF7) {
                    raw(all, from, i + 1 - from);
                    if ((sent += i + 1 - from) > 2200) { sent = 0; Thread.sleep(33); }
                    from = i + 1;
                }
                log("mirror sent " + all.length);
            } catch (Exception e) { log("mirror " + e); }
        }).start();
    }

    void out(byte[] body) {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        o.write(0xF0);
        int acc = 0, nb = 0;
        for (byte v : body) { acc |= (v & 255) << nb; nb += 8; while (nb >= 7) { o.write(acc & 127); acc >>>= 7; nb -= 7; } }
        if (nb > 0) o.write(acc & 127);
        o.write(0xF7);
        byte[] a = o.toByteArray();
        try { getOutputPortReceivers()[0].send(a, 0, a.length); } catch (Exception e) { log("send " + e); }
    }
    static byte[] unpack(byte[] s) {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        int acc = 0, nb = 0;
        for (int i = 1; i < s.length - 1; i++) { acc |= (s[i] & 127) << nb; nb += 7; while (nb >= 8) { o.write(acc & 255); acc >>>= 8; nb -= 8; } }
        return o.toByteArray();
    }
    void identity() {
        byte[] d = new byte[34];
        d[1] = 0x59; d[2] = 0x11;
        byte[] t = id.getBytes();
        System.arraycopy(t, 0, d, 6, t.length);
        out(d);
    }
    byte[] ask(long addr, int len) throws Exception {
        byte[] u = new byte[15];
        u[1] = 0x59; u[2] = 0x30; u[3] = 8;
        for (int i = 0; i < 4; i++) u[7 + i] = (byte) (addr >> 8 * i);
        for (int i = 0; i < 3; i++) u[11 + i] = (byte) (len >> 8 * i);
        int s = 0;
        for (int i = 6; i < 14; i++) s += u[i] & 255;
        u[14] = (byte) ~s;
        answers.clear();
        out(u);
        byte[] a = answers.poll(5, TimeUnit.SECONDS);
        if (a == null) throw new Exception("no answer at " + Long.toHexString(addr));
        int n = (a[11] & 255) | (a[12] & 255) << 8;
        s = 0;
        for (int i = 6; i < 14 + n; i++) s += a[i] & 255;
        if ((byte) ~s != a[14 + n]) throw new Exception("checksum at " + addr);
        return Arrays.copyOfRange(a, 14, 14 + n);
    }
    void read(int from, int to) throws Exception {
        for (int p = from; p < to; p += 512) {
            int n = Math.min(512, to - p);
            if (!Arrays.equals(ask(p, n), Arrays.copyOfRange(want, p, p + n))) throw new Exception("other bytes at " + p);
        }
    }
    void update() {
        try {
            if (want == null) {
                ByteArrayOutputStream o = new ByteArrayOutputStream();
                try (InputStream f = getAssets().open("pink-sloop.fwsc")) { byte[] t = new byte[65536]; for (int n; (n = f.read(t)) > 0; ) o.write(t, 0, n); }
                byte[] w = o.toByteArray();
                o.reset();
                for (int i = 0; i < w.length; i++) if (i >= 960 || i % 48 != 47) o.write(w[i]);
                want = o.toByteArray();
            }
            boolean loader = id.startsWith("ota-");
            log((loader ? "loader" : "step 1") + " begins");
            read(0, loader ? want.length : 74 * 512);
            String end = new String(ask(loader ? 0xF0000000L : 0xE0000000L, 8));
            log((loader ? "WHOLE IMAGE OK, " + want.length : "step 1 ok") + " " + end.trim());
            away = true;
            id = loader ? "FM-1_900" : "ota-FM-1_900";
            Thread.sleep(5000);
            away = false;
        } catch (Exception e) { log("FAILED " + e); }
        serving = false;
    }
}
