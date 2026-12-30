// SPDX-License-Identifier: GPL-3.0-or-later
package io.github.deveshrai.facet;

import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.content.Context;
import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.Process;
import android.os.SystemClock;

import org.qtproject.qt.android.bindings.QtActivity;

// The preview: Facet's program once more, in a process of its own (see the manifest), so that a
// preview that hangs or crashes leaves the editor alone.
public class ViewerActivity extends QtActivity
{
    private static final String ARGUMENTS = "arguments";

    // ---- called by the editor, in its own process

    // The process of the preview, 0 if there is none.
    private static int pid(Context context)
    {
        ActivityManager m = (ActivityManager) context.getSystemService(Context.ACTIVITY_SERVICE);
        for (ActivityManager.RunningAppProcessInfo p : m.getRunningAppProcesses())
            if (p.processName.endsWith(":viewer"))
                return p.pid;
        return 0;
    }

    public static void start(Context context, String arguments)
    {
        // The one before has to be gone: Qt starts once in a process, and would otherwise start the
        // activity again by itself, without the arguments, which makes a second editor.
        int old = pid(context);
        if (old != 0)
            Process.killProcess(old);
        for (int i = 0; i < 100 && pid(context) == old && old != 0; ++i)
            SystemClock.sleep(10);

        Intent i = new Intent(context, ViewerActivity.class);
        i.putExtra(ARGUMENTS, arguments);
        // Beside the editor where Android can do that, otherwise over it.
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_LAUNCH_ADJACENT
                   | Intent.FLAG_ACTIVITY_CLEAR_TASK);
        context.startActivity(i);
    }

    // Back sends it to the background. It is still as it was.
    public static void bringToFront(Context context)
    {
        Intent i = new Intent(context, ViewerActivity.class);
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_LAUNCH_ADJACENT);
        context.startActivity(i);
    }

    public static void endSoon(Context context)
    {
        final int now = pid(context);
        if (now != 0)
            new Handler(Looper.getMainLooper()).postDelayed(() -> {
                if (pid(context) == now)
                    Process.killProcess(now);
            }, 700);
    }

    // Whether this preview ended by a mistake, and wasn't closed.
    public static boolean crashed(Context context, int pid)
    {
        if (Build.VERSION.SDK_INT < 30)
            return false;
        ActivityManager m = (ActivityManager) context.getSystemService(Context.ACTIVITY_SERVICE);
        for (ApplicationExitInfo i : m.getHistoricalProcessExitReasons(null, pid, 1))
            return i.getReason() == ApplicationExitInfo.REASON_CRASH || i.getReason() == ApplicationExitInfo.REASON_CRASH_NATIVE;
        return false;
    }

    // ---- in the preview's process

    @Override
    public void onCreate(Bundle state)
    {
        String arguments = getIntent().getStringExtra(ARGUMENTS);
        // Without them, a viewer that finds nobody to talk to and ends; never an editor.
        appendApplicationParameters(arguments != null ? arguments : "--viewer none --control none");
        super.onCreate(state);
    }

    // Closed with Back, or it quits: gone at once, so that the editor knows.
    @Override
    public void onPause()
    {
        super.onPause();
        if (isFinishing())
            Process.killProcess(Process.myPid());
    }
}
