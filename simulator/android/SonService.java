// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.IBinder;
import android.os.PowerManager;
import android.util.Log;
import androidx.core.app.NotificationCompat;
import androidx.core.app.ServiceCompat;
import androidx.core.content.ContextCompat;

/** Keeps the sound going with the app in the background or the screen off; its notification says so and stops it. */
public class SonService extends Service {
    private static final String STOP = "stop", CHANNEL = "son";
    static volatile int want;                               // 0 nothing, 1 the real FM-1 (USB in), 2 the simulator's own music
    private static SonService here;
    private PowerManager.WakeLock awake;

    /** (called with the app in front, or just leaving it: later Android refuses) */
    static synchronized void set(Context c, int to) {
        if (to == want && (to == 0 || here != null)) return;
        want = to;
        try {
            if (to != 0) ContextCompat.startForegroundService(c, new Intent(c, SonService.class));
            else if (here != null) here.leave();
        } catch (Exception e) { Log.w("PinkSloop", "background: " + e); }
    }

    /** the notification's words, in the language of the pages (SonPlugin.words) */
    private String word(String k, String fr) { return getSharedPreferences("mots", MODE_PRIVATE).getString(k, fr); }

    @Override
    public void onCreate() {
        here = this;
        if (Build.VERSION.SDK_INT >= 26) getSystemService(NotificationManager.class)
            .createNotificationChannel(new NotificationChannel(CHANNEL, word("channel", "Son en arrière-plan"), NotificationManager.IMPORTANCE_LOW));
        awake = ((PowerManager) getSystemService(POWER_SERVICE)).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "pinksloop:son");
        awake.setReferenceCounted(false);
    }

    @Override
    public int onStartCommand(Intent i, int flags, int id) {
        if (i != null && STOP.equals(i.getAction())) SonPlugin.halt();
        int k = want, type = 0;
        if (Build.VERSION.SDK_INT >= 29) type = ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK;
        if (Build.VERSION.SDK_INT >= 30 && k == 1) type |= ServiceInfo.FOREGROUND_SERVICE_TYPE_MICROPHONE;
        PendingIntent open = PendingIntent.getActivity(this, 0, new Intent(this, MainActivity.class).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP), PendingIntent.FLAG_IMMUTABLE);
        PendingIntent stop = PendingIntent.getService(this, 1, new Intent(this, SonService.class).setAction(STOP), PendingIntent.FLAG_IMMUTABLE);
        Notification n = new NotificationCompat.Builder(this, CHANNEL).setSmallIcon(android.R.drawable.ic_media_play).setContentTitle("Pink Sloop")
            .setContentText(k == 2 ? word("sim", "Le simulateur joue") : word("relay", "La FM-1 joue sur le téléphone")).setContentIntent(open).setOngoing(true).setSilent(true)
            .addAction(android.R.drawable.ic_media_pause, word("stop", "Arrêter"), stop).build();
        try { ServiceCompat.startForeground(this, 1, n, type); } catch (Exception e) { Log.w("PinkSloop", "background: " + e); }
        if (want == 0) leave();
        else awake.acquire(12 * 3600 * 1000L);
        return START_NOT_STICKY;
    }

    private void leave() {
        ServiceCompat.stopForeground(this, ServiceCompat.STOP_FOREGROUND_REMOVE);
        stopSelf();
    }

    @Override
    public void onDestroy() {
        if (here == this) here = null;
        if (awake.isHeld()) awake.release();
    }

    @Override
    public IBinder onBind(Intent i) { return null; }
}
