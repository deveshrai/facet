// SPDX-License-Identifier: GPL-3.0-or-later
package io.github.deveshrai.facet;

import android.content.Context;
import android.content.Intent;
import android.os.Bundle;

import org.qtproject.qt.android.bindings.QtActivity;

// The preview: Facet's program once more, in a process of its own (see the manifest), so that a
// preview that hangs or crashes leaves the editor alone.
public class ViewerActivity extends QtActivity
{
    private static final String ARGUMENTS = "arguments";

    public static void start(Context context, String arguments)
    {
        Intent i = new Intent(context, ViewerActivity.class);
        i.putExtra(ARGUMENTS, arguments);
        // Beside the editor where Android can do that, otherwise over it.
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_LAUNCH_ADJACENT
                   | Intent.FLAG_ACTIVITY_CLEAR_TASK);
        context.startActivity(i);
    }

    @Override
    public void onCreate(Bundle state)
    {
        appendApplicationParameters(getIntent().getStringExtra(ARGUMENTS));
        super.onCreate(state);
    }

    @Override
    public void onDestroy()
    {
        super.onDestroy();
        if (isFinishing())
            System.exit(0); // Qt can't start a second time in the same process
    }
}
