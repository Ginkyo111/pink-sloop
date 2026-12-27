// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

/** MIDI bytes, cut anyhow, into whole channel messages (running status; the clock and SysEx are passed over). */
final class Flux {
    interface To { void message(int status, int a, int b); }
    private int st, n, a;

    void feed(byte[] m, int at, int count, To to) {
        for (int i = at; i < at + count; i++) {
            int v = m[i] & 255;
            if (v >= 0xF8) continue;                            // real time: anywhere, even inside a message
            if (v >= 0x80) { st = v < 0xF0 ? v : 0; n = 0; continue; }
            if (st == 0) continue;
            boolean one = (st & 0xF0) == 0xC0 || (st & 0xF0) == 0xD0;
            if (one) to.message(st, v, 0);
            else if (n == 0) { a = v; n = 1; }
            else { n = 0; to.message(st, a, v); }
        }
    }
}
