package com.mediumdev.scancore;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Bundle;

// Opens a video in another player app (Web Video Caster, MX Player, VLC,
// mpv, Just Player…) through the system's chooser, or straight into Web
// Video Caster when that package is asked for. Headers go in both the
// MX/VLC "headers" array and Android's HTTP_HEADERS bundle, which Web
// Video Caster reads.
public final class ExternalPlayer {
    public static final String WEB_VIDEO_CASTER = "com.instantbits.cast.webvideo";

    private ExternalPlayer() {}

    public static boolean installed(Activity activity, String packageName) {
        try {
            activity.getPackageManager().getPackageInfo(packageName, 0);
            return true;
        } catch (PackageManager.NameNotFoundException e) {
            return false;
        } catch (Exception e) {
            return false;
        }
    }

    public static boolean open(Activity activity, String url, String title, String[] headers, int positionMs,
                               String[] subtitles, String[] subtitleNames, String packageName) {
        try {
            final Uri uri = Uri.parse(url);
            final Intent intent = new Intent(Intent.ACTION_VIEW);
            intent.addCategory(Intent.CATEGORY_DEFAULT);
            // video/* is what Web Video Caster's intent filter matches.
            intent.setDataAndType(uri, "video/*");
            intent.putExtra("title", title);
            intent.putExtra("headers", headers);
            intent.putExtra("position", positionMs);
            intent.putExtra("secure_uri", true);
            final Bundle http = new Bundle();
            if (headers != null) {
                for (int i = 0; i + 1 < headers.length; i += 2)
                    http.putString(headers[i], headers[i + 1]);
            }
            intent.putExtra("android.media.intent.extra.HTTP_HEADERS", http);
            if (subtitles != null && subtitles.length > 0) {
                final Uri[] subs = new Uri[subtitles.length];
                for (int i = 0; i < subtitles.length; ++i)
                    subs[i] = Uri.parse(subtitles[i]);
                intent.putExtra("subs", subs);
                intent.putExtra("subs.name", subtitleNames);
                intent.putExtra("subtitle", subtitles[0]);
            }
            if (packageName != null && !packageName.isEmpty()) {
                intent.setPackage(packageName);
                activity.startActivity(intent);
                return true;
            }
            final Intent chooser = Intent.createChooser(intent, title);
            activity.startActivity(chooser);
            return true;
        } catch (Exception e) {
            return false;
        }
    }
}
