// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

/** Brings quiet music up to a steady loudness (26 dB at most, slowly, never on silence), then keeps every peak under the ceiling. */
final class Ampli {
    static final double GOAL = 0.2, MOST = 20, GATE = 0.0025;       // -14 dBFS RMS; +26 dB; quieter than -52 dBFS: as it was
    private static final int AHEAD = 96;                            // frames the limiter sees before they are heard (2 ms)
    private static final float TOP = 0.96f;
    private final float[] late = new float[2 * AHEAD], need = new float[AHEAD], low = new float[AHEAD];
    private final float soft, up, down;
    private double power = 0, sum = AHEAD;
    private int at;
    float gain = 1, volume = 1;

    Ampli(int rate) {
        soft = 1f / (rate * 0.4f);
        up = 1f / (rate * 1.2f);
        down = 1f / (rate * 0.12f);
        java.util.Arrays.fill(need, 1);
        java.util.Arrays.fill(low, 1);
    }

    void run(short[] s, int n) {
        for (int i = 0; i < n; i++) {
            float l = s[2 * i] / 32768f, r = s[2 * i + 1] / 32768f, m = Math.max(l * l, r * r);
            if (m > GATE * GATE || power > GATE * GATE) power += (m * 0.7 - power) * soft;
            if (power > GATE * GATE) {
                float want = (float) Math.max(1, Math.min(MOST, GOAL / Math.sqrt(power)));
                gain += (want - gain) * (want > gain ? up : down);
            }
            l *= gain; r *= gain;
            float top = Math.max(Math.abs(l), Math.abs(r)), k = top > TOP ? TOP / top : 1, least = k;
            need[at] = k;
            for (float v : need) if (v < least) least = v;          // the strictest of the frames ahead ...
            sum += least - low[at];
            low[at] = least;
            float g = (float) Math.min(1, sum / AHEAD);             // ... reached in a straight line, in time
            int j = (at + 1) % AHEAD;
            float a = late[2 * j] * g, b = late[2 * j + 1] * g;
            late[2 * at] = l; late[2 * at + 1] = r;
            at = j;
            s[2 * i] = clip(a * volume);
            s[2 * i + 1] = clip(b * volume);
        }
    }

    private static short clip(float v) { return (short) Math.max(-32768, Math.min(32767, Math.round(v * 32768))); }
}
