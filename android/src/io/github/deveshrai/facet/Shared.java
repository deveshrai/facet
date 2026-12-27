// SPDX-License-Identifier: GPL-3.0-or-later
package io.github.deveshrai.facet;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.Settings;

// Documents, Download and memory cards. An editor for whole folders of files needs plain access to
// them: Android calls that "All files access" and lets people switch it on in Settings.
public class Shared
{
    public static boolean allowed(Context context)
    {
        if (Build.VERSION.SDK_INT >= 30)
            return Environment.isExternalStorageManager();
        return context.checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED;
    }

    public static void ask(Context context)
    {
        if (Build.VERSION.SDK_INT < 30) {
            if (context instanceof Activity)
                ((Activity) context).requestPermissions(new String[] {Manifest.permission.READ_EXTERNAL_STORAGE,
                                                                      Manifest.permission.WRITE_EXTERNAL_STORAGE}, 1);
            return;
        }
        Intent i = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:" + context.getPackageName()));
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        try {
            context.startActivity(i);
        } catch (Exception e) { // some devices only have the list of all apps
            context.startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        }
    }
}
