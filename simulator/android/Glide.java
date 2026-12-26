// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

/**
 * The FM-1's clock and the phone's are not the same: stereo resampling by a ratio very near 1, steered by how much
 * waits to be played, so that the sound neither runs dry nor piles up. No Android in here: it is tested on a computer.
 */
final class Glide {
    static final int TAPS = 16, PHASES = 256;
    private static final float[] SINC = new float[(PHASES + 1) * TAPS];
    static {
        for (int p = 0; p <= PHASES; p++) {
            double sum = 0;
            for (int i = 0; i < TAPS; i++) {
                double x = i - (TAPS / 2 - 1) - p / (double) PHASES, w = x / (TAPS / 2);
                double v = Math.abs(w) >= 1 ? 0 : (x == 0 ? 1 : Math.sin(Math.PI * x) / (Math.PI * x)) * (0.42 + 0.5 * Math.cos(Math.PI * w) + 0.08 * Math.cos(2 * Math.PI * w));
                SINC[p * TAPS + i] = (float) v;
                sum += v;
            }
            for (int i = 0; i < TAPS; i++) SINC[p * TAPS + i] /= sum;
        }
    }
    private final float[] past = new float[2 * TAPS * 2];       // written twice: a window never wraps
    private int w;
    private double pos;                                         // of the next frame out, in frames in
    double step = 1, level;
    int target;

    Glide(int target) { this.target = target; level = target; }

    /** waiting: frames written and not yet played */
    void steer(int waiting) {
        level += (waiting - level) * 0.005;
        step = 1 + Math.max(-0.004, Math.min(0.004, (level - target) * 4e-6));
    }

    /** n frames in, returns the frames written to out (room for n + n / 100 + 2) */
    int run(short[] in, int n, short[] out) {
        int o = 0;
        for (int i = 0; i < n; i++) {
            for (int c = 0; c < 2; c++) past[2 * w + c] = past[2 * (w + TAPS) + c] = in[2 * i + c];
            w = (w + 1) % TAPS;
            while (pos < 1) {
                double at = pos * PHASES;
                int p = (int) at;
                float f = (float) (at - p), l = 0, r = 0;
                for (int k = 0; k < TAPS; k++) {
                    float a = SINC[p * TAPS + k], g = a + f * (SINC[(p + 1) * TAPS + k] - a);
                    l += g * past[2 * (w + k)];
                    r += g * past[2 * (w + k) + 1];
                }
                out[2 * o] = clip(l);
                out[2 * o++ + 1] = clip(r);
                pos += step;
            }
            pos -= 1;
        }
        return o;
    }

    private static short clip(float v) { return (short) Math.max(-32768, Math.min(32767, Math.round(v))); }
}
