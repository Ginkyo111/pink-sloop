// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

import android.Manifest;
import android.annotation.SuppressLint;
import android.content.Context;
import android.content.SharedPreferences;
import android.media.AudioAttributes;
import android.media.AudioDeviceCallback;
import android.media.AudioDeviceInfo;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioRecord;
import android.media.AudioTimestamp;
import android.media.AudioTrack;
import android.media.MediaRecorder;
import android.os.Build;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.os.Process;
import android.util.Base64;
import com.getcapacitor.JSObject;
import com.getcapacitor.PermissionState;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import com.getcapacitor.annotation.Permission;
import com.getcapacitor.annotation.PermissionCallback;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

/**
 * The real FM-1's sound (its USB audio input) on the phone's speaker, or on what is connected to the phone, while the
 * FM-1 goes on playing on its own. Never the phone's microphone: silent until the input is known to be the USB one.
 * And, for the studio's samples only, that microphone (Mic): with the FM-1 plugged in Android would give its USB input instead.
 */
@CapacitorPlugin(name = "Son", permissions = {@Permission(strings = {Manifest.permission.RECORD_AUDIO}, alias = "son"),
    @Permission(strings = {"android.permission.POST_NOTIFICATIONS"}, alias = "avis")})
public class SonPlugin extends Plugin {
    private static final class Run {
        volatile boolean go = true, on, far;                 // far: on something other than the phone's own speaker
        volatile String why = "";
        volatile float peak, gain = 1;
        volatile int waiting, target, dry, rate;
        volatile long in, out, dropped;
        volatile int cap;                                    // ms from the FM-1's packet to here, as Android tells it
        volatile int late;                                   // ms from here to the ear, as Android tells it (0: not told)
        volatile boolean fast;
        volatile double step = 1;
        volatile Bande tape;                                 // being recorded
        Thread thread;
    }
    private Run run;
    private volatile float volume = 1;                          // the FM-1's MASTER, when its own output is silent
    private static SonPlugin here;

    @Override
    public void load() { here = this; }

    /** the notification's button */
    static void halt() {
        SonPlugin p = here;
        if (p == null) { SonService.want = 0; return; }
        new Thread(p::end).start();
        p.getBridge().eval("try{if(!rst)ac.suspend()}catch(e){}", null);
    }

    private static boolean usb(AudioDeviceInfo d) {
        return d != null && (d.getType() == AudioDeviceInfo.TYPE_USB_DEVICE || d.getType() == AudioDeviceInfo.TYPE_USB_HEADSET || d.getType() == AudioDeviceInfo.TYPE_USB_ACCESSORY);
    }

    private static AudioDeviceInfo find(AudioManager m, boolean input) {
        AudioDeviceInfo best = null;
        for (AudioDeviceInfo d : m.getDevices(input ? AudioManager.GET_DEVICES_INPUTS : AudioManager.GET_DEVICES_OUTPUTS)) {
            if (!input) { if (d.getType() == AudioDeviceInfo.TYPE_BUILTIN_SPEAKER) return d; continue; }
            if (!usb(d)) continue;
            if (String.valueOf(d.getProductName()).matches("(?i).*(felucca|fm-?1|sloop).*")) return d;
            best = d;
        }
        return best;
    }

    /** {out: "speaker" | "auto"}; {trial: true}: the phone's own input, played silently (the trial in a virtual phone) */
    @PluginMethod
    public void start(PluginCall call) {
        boolean tell = Build.VERSION.SDK_INT >= 33 && getPermissionState("avis") == PermissionState.PROMPT;      // (asked once; the sound does without)
        if (getPermissionState("son") != PermissionState.GRANTED || tell) requestPermissionForAliases(tell ? new String[] {"son", "avis"} : new String[] {"son"}, call, "asked");
        else begin(call);
    }

    @PermissionCallback
    private void asked(PluginCall call) {
        if (getPermissionState("son") == PermissionState.GRANTED) begin(call);
        else call.reject("refuse");
    }

    private synchronized void begin(PluginCall call) {
        end(false);
        boolean speaker = !"auto".equals(call.getString("out")), trial = Boolean.TRUE.equals(call.getBoolean("trial", false));
        Run r = run = new Run();
        SonService.set(getContext(), 1);
        r.thread = new Thread(() -> {
            try { relay(r, speaker, trial, call); }
            catch (Exception e) { r.why = "erreur"; if (r.on) r.on = false; else call.reject(String.valueOf(e.getMessage())); }
            r.on = false;
            if (run == r) SonService.set(getContext(), 0);
        }, "fm1-son");
        r.thread.start();
    }

    private void end() { end(true); }
    private synchronized void end(boolean all) {
        Run r = run;
        run = null;
        if (all) SonService.set(getContext(), 0);
        if (r == null) return;
        r.go = false;
        try { r.thread.join(1500); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
    }

    @PluginMethod
    public void stop(PluginCall call) { end(); call.resolve(); }

    /** {on}: the simulator's own music goes on in the background */
    @PluginMethod
    public void hold(PluginCall call) {
        if (run == null || !run.on) SonService.set(getContext(), Boolean.TRUE.equals(call.getBoolean("on", false)) ? 2 : 0);
        call.resolve();
    }

    /** {v}: 0 .. 1 */
    @PluginMethod
    public void volume(PluginCall call) {
        volume = Math.max(0f, Math.min(1f, call.getFloat("v", 1f)));
        call.resolve();
    }

    /** {relay, sim, stop, channel}: the notification's words, in the pages' language */
    @PluginMethod
    public void words(PluginCall call) {
        SharedPreferences.Editor e = getContext().getSharedPreferences("mots", Context.MODE_PRIVATE).edit();
        for (String k : new String[] {"relay", "sim", "stop", "channel"}) if (call.getString(k) != null) e.putString(k, call.getString(k));
        e.apply();
        call.resolve();
    }

    /** {on}: records the FM-1's sound as it comes, while the relay runs; it ends with it */
    @PluginMethod
    public void record(PluginCall call) {
        Run r = run;
        if (r == null || !r.on) { call.reject("arret"); return; }
        try {
            if (Boolean.TRUE.equals(call.getBoolean("on", false))) {
                if (r.tape == null) {
                    if (getContext().getCacheDir().getUsableSpace() < 200L << 20) { call.reject("place"); return; }
                    r.tape = new Bande(new File(getContext().getCacheDir(), "FM-1 " + new SimpleDateFormat("yyyy-MM-dd HH.mm.ss", Locale.ROOT).format(new Date()) + ".wav"), r.rate);
                }
            } else { Bande b = r.tape; r.tape = null; if (b != null) keep(b); }
            call.resolve();
        } catch (Exception e) { call.reject(String.valueOf(e.getMessage())); }
    }

    /** a finished recording goes to the phone's Music, in Pink Sloop; the page is told {name, seconds} or {error} */
    private void keep(Bande b) {
        new Thread(() -> {
            JSObject o = new JSObject();
            try {
                if (!b.close()) throw new Exception("vide");
                if (Build.VERSION.SDK_INT >= 29) {
                    PrisesPlugin.add(getContext(), b.file, b.file.getName());
                    o.put("where", "Musique/Pink Sloop");
                } else {
                    File to = new File(getContext().getExternalFilesDir(Environment.DIRECTORY_MUSIC), b.file.getName());
                    try (InputStream i = new FileInputStream(b.file); OutputStream w = new FileOutputStream(to)) { PrisesPlugin.copy(i, w); }
                    o.put("where", to.getParent());
                }
                o.put("name", b.file.getName()).put("seconds", b.frames / b.rate);
            } catch (Exception e) {
                o.put("error", String.valueOf(e.getMessage()));
            }
            b.file.delete();
            notifyListeners("tape", o, true);
        }, "fm1-garde").start();
    }

    @PluginMethod
    public void state(PluginCall call) {
        Run r = run;
        JSObject o = new JSObject();
        if (r == null) { call.resolve(o.put("on", false).put("why", "")); return; }
        o.put("on", r.on).put("why", r.why).put("peak", r.peak).put("ms", r.rate == 0 ? 0 : r.waiting * 1000 / r.rate).put("target", r.rate == 0 ? 0 : r.target * 1000 / r.rate)
            .put("dry", r.dry).put("far", r.far).put("gain", r.gain).put("late", r.late).put("cap", r.cap).put("fast", r.fast).put("dropped", r.dropped).put("in", r.in).put("out", r.out).put("step", r.step).put("rate", r.rate)
            .put("rec", r.tape == null ? -1 : r.tape.frames / r.rate);
        r.peak = 0;
        call.resolve(o);
    }

    /** the phone's own microphone, one channel, 30 s at most; the FM-1's relay may go on beside it */
    private static final class Mic {
        volatile boolean go = true, on;
        volatile float peak;
        volatile int frames, rate;
        volatile String why = "";
        final ByteArrayOutputStream kept = new ByteArrayOutputStream(1 << 18);
        Thread thread;
    }
    private Mic mic;

    /** resolves once it is heard; refused: "refuse" (permission), "pris" (Android gives another input, or silence) */
    @PluginMethod
    public void micStart(PluginCall call) {
        if (getPermissionState("son") != PermissionState.GRANTED) requestPermissionForAlias("son", call, "askedMic");
        else micBegin(call);
    }

    @PermissionCallback
    private void askedMic(PluginCall call) {
        if (getPermissionState("son") == PermissionState.GRANTED) micBegin(call);
        else call.reject("refuse");
    }

    private synchronized void micBegin(PluginCall call) {
        micOff();
        boolean trial = Boolean.TRUE.equals(call.getBoolean("trial", false));
        Mic k = mic = new Mic();
        k.thread = new Thread(() -> {
            try { micRun(k, trial, call); }
            catch (Exception e) { if (!k.on) call.reject("pris"); }
            k.on = false;
        }, "fm1-micro");
        k.thread.start();
    }

    private synchronized Mic micOff() {
        Mic k = mic;
        mic = null;
        if (k == null) return null;
        k.go = false;
        try { k.thread.join(1500); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
        return k;
    }

    /** {on, s, p}: still recording, its seconds, the loudest since the last time */
    @PluginMethod
    public void micState(PluginCall call) {
        Mic k = mic;
        JSObject o = new JSObject();
        if (k == null) { call.resolve(o.put("on", false)); return; }
        o.put("on", k.on).put("s", k.rate == 0 ? 0 : (double) k.frames / k.rate).put("p", k.peak);
        k.peak = 0;
        call.resolve(o);
    }

    /** {keep}: it stops; {rate, pcm}: 16 bits, one channel, base64 */
    @PluginMethod
    public void micStop(PluginCall call) {
        Mic k = micOff();
        JSObject o = new JSObject();
        if (k != null && Boolean.TRUE.equals(call.getBoolean("keep", false)))
            o.put("rate", k.rate).put("pcm", Base64.encodeToString(k.kept.toByteArray(), Base64.NO_WRAP));
        call.resolve(o);
    }

    @SuppressLint("MissingPermission")
    private void micRun(Mic k, boolean trial, PluginCall call) throws Exception {
        Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO);
        AudioManager m = (AudioManager) getContext().getSystemService(Context.AUDIO_SERVICE);
        AudioDeviceInfo own = null;
        for (AudioDeviceInfo d : m.getDevices(AudioManager.GET_DEVICES_INPUTS)) if (d.getType() == AudioDeviceInfo.TYPE_BUILTIN_MIC && own == null) own = d;
        int ch = AudioFormat.CHANNEL_IN_MONO, f = AudioFormat.ENCODING_PCM_16BIT;
        for (int source : new int[] {MediaRecorder.AudioSource.VOICE_RECOGNITION, MediaRecorder.AudioSource.MIC, MediaRecorder.AudioSource.CAMCORDER})     // (the first: no gain or filter of Android's)
            for (int rate : new int[] {48000, 44100}) {
                if (!k.go) { call.reject("arret"); return; }
                AudioRecord a = null;
                try {
                    a = new AudioRecord(source, rate, ch, f, Math.max(AudioRecord.getMinBufferSize(rate, ch, f), rate / 5 * 2));
                    if (a.getState() != AudioRecord.STATE_INITIALIZED || own != null && !a.setPreferredDevice(own)) continue;
                    a.startRecording();
                    if (a.getRecordingState() != AudioRecord.RECORDSTATE_RECORDING) continue;
                    k.rate = rate;
                    k.frames = 0;
                    k.kept.reset();
                    if (micRead(k, a, trial, call)) return;
                } catch (IllegalArgumentException | IllegalStateException e) { /* the next one */ }
                finally { if (a != null) { try { a.stop(); } catch (Exception e) { /* gone */ } a.release(); } }
            }
        call.reject("pris");
    }

    /** false: it is not the microphone, or nothing at all comes from it (0.4 s to know) */
    private static boolean micRead(Mic k, AudioRecord a, boolean trial, PluginCall call) {
        short[] in = new short[k.rate / 50];
        byte[] b = new byte[in.length * 2];
        boolean any = false;
        while (k.go && k.frames < 30 * k.rate) {
            int n = a.read(in, 0, in.length);
            if (n <= 0) return k.on;
            float pk = k.peak;
            for (int i = 0; i < n; i++) {
                any |= in[i] != 0;
                pk = Math.max(pk, Math.abs(in[i]) / 32768f);
                b[2 * i] = (byte) in[i];
                b[2 * i + 1] = (byte) (in[i] >> 8);
            }
            k.peak = pk;
            k.kept.write(b, 0, 2 * n);
            k.frames += n;
            if (!k.on && k.frames >= k.rate * 2 / 5) {
                AudioDeviceInfo now = a.getRoutedDevice();
                if (!trial && (usb(now) || !any)) return false;
                k.on = true;
                call.resolve(new JSObject().put("name", now == null ? "" : now.getType() + " " + now.getProductName()).put("rate", k.rate));
            }
        }
        if (!k.on) call.reject("arret");
        return true;
    }

    /** the application left: the microphone never goes on behind it (the relay does) */
    @Override
    protected void handleOnStop() { if (mic != null) new Thread(this::micOff).start(); }

    @Override
    protected void handleOnDestroy() { micOff(); end(); }

    @SuppressLint("MissingPermission")
    private static AudioRecord input(int rate, AudioDeviceInfo from) {
        int ch = AudioFormat.CHANNEL_IN_STEREO, min = AudioRecord.getMinBufferSize(rate, ch, AudioFormat.ENCODING_PCM_16BIT);
        int[] sources = Build.VERSION.SDK_INT >= 24
            ? new int[] {MediaRecorder.AudioSource.UNPROCESSED, MediaRecorder.AudioSource.VOICE_RECOGNITION, MediaRecorder.AudioSource.MIC}
            : new int[] {MediaRecorder.AudioSource.VOICE_RECOGNITION, MediaRecorder.AudioSource.MIC};
        for (int s : sources) {
            AudioRecord a = null;
            try {
                a = new AudioRecord(s, rate, ch, AudioFormat.ENCODING_PCM_16BIT, Math.max(min, rate / 5 * 4));
                if (a.getState() == AudioRecord.STATE_INITIALIZED && (from == null || a.setPreferredDevice(from))) {
                    a.startRecording();
                    if (a.getRecordingState() == AudioRecord.RECORDSTATE_RECORDING) return a;
                }
            } catch (Exception e) { /* the next one */ }
            if (a != null) a.release();
        }
        return null;
    }

    private void relay(Run r, boolean speaker, boolean trial, PluginCall call) throws Exception {
        Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_AUDIO);
        AudioManager m = (AudioManager) getContext().getSystemService(Context.AUDIO_SERVICE);
        AudioDeviceInfo from = null;
        for (int i = 0; !trial && from == null && i < 15 && r.go; i++) {        // (just plugged: its audio comes after its MIDI)
            from = find(m, true);
            if (from == null) Thread.sleep(200);
        }
        if (from == null && !trial) { call.reject("absente"); return; }
        final int id = from == null ? -1 : from.getId();                        // gone: told at once, before Android gives the phone's microphone in its place (a real feedback)
        final boolean[] gone = {false};
        AudioDeviceCallback eye = new AudioDeviceCallback() {
            @Override public void onAudioDevicesRemoved(AudioDeviceInfo[] l) { for (AudioDeviceInfo d : l) if (d.getId() == id) gone[0] = true; }
        };
        m.registerAudioDeviceCallback(eye, new Handler(Looper.getMainLooper()));
        int rate = 48000;
        try { rate = Integer.parseInt(m.getProperty(AudioManager.PROPERTY_OUTPUT_SAMPLE_RATE)); } catch (Exception e) { /* 48000 */ }
        if (!speaker) rate = AudioTrack.getNativeOutputSampleRate(AudioManager.STREAM_MUSIC);     // (the Bluetooth's own rate: a fast track needs it)
        if (rate < 44100 || rate > 48000) rate = 48000;
        AudioRecord rec = null;
        AudioTrack play = null;
        try {
            rec = input(rate, from);
            if (rec == null) { call.reject("occupee"); return; }
            int ch = AudioFormat.CHANNEL_OUT_STEREO, min = AudioTrack.getMinBufferSize(rate, ch, AudioFormat.ENCODING_PCM_16BIT);
            AudioFormat f = new AudioFormat.Builder().setSampleRate(rate).setChannelMask(ch).setEncoding(AudioFormat.ENCODING_PCM_16BIT).build();
            // a fast track said to be a game's: what makes Android ask a Bluetooth link for its low latency mode, where it has one
            AudioAttributes at = new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build();
            int bytes = Math.max(min, rate / 4 * 4);                            // room for a quarter of a second; far less waits
            if (Build.VERSION.SDK_INT >= 26) play = new AudioTrack.Builder().setAudioAttributes(at).setAudioFormat(f).setBufferSizeInBytes(bytes)
                .setTransferMode(AudioTrack.MODE_STREAM).setPerformanceMode(AudioTrack.PERFORMANCE_MODE_LOW_LATENCY).build();
            else play = new AudioTrack(at, f, bytes, AudioTrack.MODE_STREAM, AudioManager.AUDIO_SESSION_ID_GENERATE);
            if (play.getState() != AudioTrack.STATE_INITIALIZED) { call.reject("sortie"); return; }
            if (speaker) play.setPreferredDevice(find(m, false));
            play.setVolume(0);
            if (Build.VERSION.SDK_INT >= 31) play.setStartThresholdInFrames(rate / 100);     // (else it plays once its whole room is full)
            r.rate = rate;
            r.fast = Build.VERSION.SDK_INT >= 26 && play.getPerformanceMode() == AudioTrack.PERFORMANCE_MODE_LOW_LATENCY;
            int block = rate / 200, most = rate / 8;                            // 5 ms at a time; at most 125 ms waiting
            Glide g = new Glide(rate * (speaker ? 12 : 16) / 1000);              // as little as goes: more after a gap, less again when it is calm
            int floor = 0, calm = 0;
            AudioTimestamp ts = new AudioTimestamp();
            Ampli amp = new Ampli(rate);
            short[] in = new short[block * 2], out = new short[2 * (block + block / 100 + 2)], quiet = new short[most * 2];
            long written = play.write(quiet, 0, g.target * 2) / 2, head = 0;
            int lastHead = 0, checks = 0, unknown = 0, still = 0;
            boolean heard = false, sure = false, drop = false, ours = trial;
            play.play();
            while (r.go) {
                int n = rec.read(in, 0, in.length) / 2;
                if (n <= 0 || gone[0]) { play.setVolume(0); r.why = "debranchee"; break; }
                r.in += n;
                Bande b = r.tape;
                if (b != null && sure && ours && !b.add(in, n)) { r.tape = null; keep(b); }
                if (checks++ % 10 == 0) {
                    AudioDeviceInfo to = play.getRoutedDevice();
                    r.far = to != null && to.getType() != AudioDeviceInfo.TYPE_BUILTIN_SPEAKER && to.getType() != AudioDeviceInfo.TYPE_BUILTIN_EARPIECE;
                }
                if (checks % 2 == 1) {                                          // is it still the USB input? Not sure: silence meanwhile
                    AudioDeviceInfo now = rec.getRoutedDevice();
                    ours = trial || usb(now);
                    if (trial) sure = true;
                    else if (usb(now)) { sure = true; unknown = 0; }
                    else if (sure && now != null || ++unknown > (sure ? 20 : 150)) { play.setVolume(0); r.why = sure ? "debranchee" : "occupee"; break; }
                }
                if (sure && !heard) { heard = true; if (!trial) play.setVolume(1); r.on = true; call.resolve(new JSObject().put("name", from == null ? "" : String.valueOf(from.getProductName()))); }
                if (!ours) java.util.Arrays.fill(in, 0, 2 * n, (short) 0);
                int h = play.getPlaybackHeadPosition();
                still = h == lastHead ? still + 1 : 0;                          // not moving: it waits for more, nothing may be dropped
                head += h - lastHead;                                           // (the 32 bits may wrap)
                lastHead = h;
                int waiting = (int) (written - head);
                if (waiting < block / 2) {                                      // dry: a little more kept from now on
                    r.dry++;
                    drop = false;
                    g.target = Math.min(most * 3 / 4, g.target + rate / 200);
                    if (r.in > 3L * rate) floor = g.target;                     // (so much was needed: not under it again)
                    calm = 0;
                    int add = Math.max(0, g.target - Math.max(0, waiting));
                    written += Math.max(0, play.write(quiet, 0, add * 2) / 2);
                    g.level = g.target;
                } else if (still > 20 || waiting <= g.target + block) drop = false;
                else if (head > 0 && still <= 20 && waiting > g.target + rate / 33) drop = true;      // far too much (the start, the phone was busy)
                if (drop) { g.level = g.target; r.dropped += n; continue; }
                g.steer(waiting);
                if ((calm += n) > 10 * rate) {
                    calm = 0;
                    g.target = Math.max(Math.max(floor, rate / 100), g.target - rate / 500);
                }
                if (checks % 100 == 0 && play.getTimestamp(ts) && ts.framePosition > 0)
                    r.late = (int) Math.max(0, Math.min(2000, (written - ts.framePosition) * 1000 / rate - (System.nanoTime() - ts.nanoTime) / 1000000));
                if (checks % 100 == 50 && Build.VERSION.SDK_INT >= 24 && rec.getTimestamp(ts, AudioTimestamp.TIMEBASE_MONOTONIC) == AudioRecord.SUCCESS && ts.framePosition > 0)
                    r.cap = (int) Math.max(0, Math.min(500, (ts.framePosition - r.in) * 1000 / rate + (System.nanoTime() - ts.nanoTime) / 1000000));
                float pk = r.peak;
                for (int i = 0; i < 2 * n; i++) pk = Math.max(pk, Math.abs(in[i]) / 32768f);
                r.peak = pk;
                int k = g.run(in, n, out);
                amp.volume = volume;
                amp.run(out, k);
                r.gain = amp.gain;
                int done = play.write(out, 0, 2 * k);
                if (done < 0) { r.why = "sortie"; break; }
                written += done / 2;
                r.out += done / 2;
                r.waiting = waiting;
                r.target = g.target;
                r.step = g.step;
            }
            if (!heard) call.reject(r.why.isEmpty() ? "arret" : r.why);
        } finally {
            Bande b = r.tape;
            r.tape = null;
            if (b != null) keep(b);
            m.unregisterAudioDeviceCallback(eye);
            if (play != null) { play.setVolume(0); try { Thread.sleep(25); } catch (InterruptedException e) { /* (no click) */ } }
            if (rec != null) { try { rec.stop(); } catch (Exception e) { /* gone */ } rec.release(); }
            if (play != null) { try { play.pause(); play.flush(); } catch (Exception e) { /* gone */ } play.release(); }
        }
    }
}
