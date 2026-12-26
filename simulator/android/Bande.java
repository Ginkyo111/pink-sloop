// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.util.Arrays;
import java.util.concurrent.LinkedBlockingQueue;

/** A recording of the FM-1's own sound, as it comes: a stereo 16 bit WAV, written by its own thread (the sound's never waits for the disk). */
final class Bande {
    private static final short[] END = new short[0];
    private static final int MOST = 1 << 30;                    // a gigabyte: an hour and a half
    final File file;
    final int rate;
    private final LinkedBlockingQueue<short[]> todo = new LinkedBlockingQueue<>(4000);      // 20 s of patience
    private final Thread thread;
    private boolean closed;
    volatile long frames;
    volatile String error = "";

    Bande(File file, int rate) throws Exception {
        this.file = file;
        this.rate = rate;
        OutputStream o = new BufferedOutputStream(new FileOutputStream(file), 1 << 16);
        o.write(head(0, rate));
        thread = new Thread(() -> {
            try (OutputStream w = o) {
                for (short[] s; (s = todo.take()) != END; ) {
                    byte[] b = new byte[s.length * 2];
                    for (int i = 0; i < s.length; i++) { b[2 * i] = (byte) s[i]; b[2 * i + 1] = (byte) (s[i] >> 8); }
                    w.write(b);
                    frames += s.length / 2;
                }
            } catch (Exception e) { error = String.valueOf(e.getMessage()); }
        }, "fm1-bande");
        thread.start();
    }

    /** false: it ends here (full, or the disk is) */
    boolean add(short[] in, int n) { return error.isEmpty() && frames * 4 < MOST && todo.offer(Arrays.copyOf(in, 2 * n)); }

    /** the file, whole; its length told in its head */
    synchronized boolean close() throws Exception {
        if (closed) return frames > 0;
        closed = true;
        while (thread.isAlive() && !todo.offer(END)) Thread.sleep(20);
        thread.join();
        try (RandomAccessFile f = new RandomAccessFile(file, "rw")) {
            long n = Math.max(0, (f.length() - 44) / 4 * 4);        // (what is truly there, should the disk have been full)
            f.write(head(n, rate));
            f.setLength(44 + n);
            frames = n / 4;
        }
        return frames > 0;
    }

    static byte[] head(long bytes, int rate) {
        byte[] h = new byte[44];
        put(h, 0, "RIFF"); le(h, 4, 36 + bytes, 4); put(h, 8, "WAVEfmt "); le(h, 16, 16, 4); le(h, 20, 1, 2); le(h, 22, 2, 2);
        le(h, 24, rate, 4); le(h, 28, rate * 4L, 4); le(h, 32, 4, 2); le(h, 34, 16, 2); put(h, 36, "data"); le(h, 40, bytes, 4);
        return h;
    }
    private static void put(byte[] h, int at, String s) { for (int i = 0; i < s.length(); i++) h[at + i] = (byte) s.charAt(i); }
    private static void le(byte[] h, int at, long v, int n) { for (int i = 0; i < n; i++) h[at + i] = (byte) (v >> 8 * i); }
}
