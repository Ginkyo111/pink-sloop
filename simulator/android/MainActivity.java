package io.github.ginkyo111.pinksloop;

import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.View;
import android.view.WindowManager;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsCompat;
import androidx.core.view.WindowInsetsControllerCompat;
import androidx.activity.OnBackPressedCallback;
import com.getcapacitor.BridgeActivity;
import com.getcapacitor.ServerPath;

/** Full screen, the screen kept on, sound without waiting for a second touch. */
public class MainActivity extends BridgeActivity {
    @Override
    public void onCreate(Bundle state) {
        registerPlugin(MajPlugin.class);
        registerPlugin(SonPlugin.class);
        registerPlugin(TelPlugin.class);
        registerPlugin(PrisesPlugin.class);
        registerPlugin(ClavierPlugin.class);
        String pages = MajPlugin.choose(this);      // newer pages fetched from the project's releases
        if (pages != null) bridgeBuilder.setServerPath(new ServerPath(ServerPath.PathType.BASE_PATH, pages));
        super.onCreate(state);
        guard();
        getOnBackPressedDispatcher().addCallback(this, new OnBackPressedCallback(true) {
            @Override
            public void handleOnBackPressed() {
                if (MajPlugin.busy) return;                     // (never while the FM-1 is being written)
                getBridge().getWebView().evaluateJavascript("!!(window.back&&back())", done -> { if (!"true".equals(done)) moveTaskToBack(true); });      // an open page closes first
            }
        });
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        ground(this, getBridge().getWebView(), 0xFF000000);
        getBridge().getWebView().getSettings().setMediaPlaybackRequiresUserGesture(false);
        getBridge().getWebView().setOverScrollMode(View.OVER_SCROLL_NEVER);     // no stretching at the edges
        getBridge().getWebView().setVerticalScrollBarEnabled(false);
        getBridge().getWebView().setHorizontalScrollBarEnabled(false);
        if (Build.VERSION.SDK_INT >= 28) {          // the page goes on beside the camera's hole; its buttons stay clear of it
            WindowManager.LayoutParams p = getWindow().getAttributes();
            p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(p);
        }
        hideBars();
    }

    /**
     * The web view's MIDI opens a device as it is told of it, and throws on the main thread if the device has left again
     * meanwhile - as an FM-1 that restarts during its update may. That one error is let go; every other one is not.
     */
    /** The window behind the page has its colour: the phone's own grey showed in the round corners of the pages. */
    static void ground(android.app.Activity a, View web, int c) {
        a.getWindow().setBackgroundDrawable(new android.graphics.drawable.ColorDrawable(c));
        web.setBackgroundColor(c);
    }

    private static boolean guarded;
    private static void guard() {
        if (guarded) return;
        guarded = true;
        new Handler(Looper.getMainLooper()).post(() -> {
            while (true) {
                try { Looper.loop(); return; }
                catch (IllegalArgumentException e) {
                    if (!String.valueOf(e.getMessage()).startsWith("device does not exist")) throw e;
                    Log.w("PinkSloop", "a MIDI device left as it was opened");
                }
            }
        });
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) hideBars();
    }

    private void hideBars() {
        WindowCompat.setDecorFitsSystemWindows(getWindow(), false);
        WindowInsetsControllerCompat c = WindowCompat.getInsetsController(getWindow(), getWindow().getDecorView());
        c.setSystemBarsBehavior(WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
        c.hide(WindowInsetsCompat.Type.systemBars());
    }
}
