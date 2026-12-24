package com.mediumdev.scancore;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.webkit.WebView;

import org.qtproject.qt.android.bindings.QtService;

// SCANCORE without a window, for LibraryCheckJob: Qt runs main() here with
// --library-check (AndroidManifest.xml), in a process of its own (Qt cannot
// start a service in the process of its activity). It checks the library,
// posts the notifications and ends.
public class LibraryCheckService extends QtService {
    private static final int FOREGROUND_ID = 4721;
    private static final String CHANNEL = "library-check";

    @Override
    public void onCreate() {
        // The activity process may still be cached with its own WebView.
        // A second process must use another data directory or Chromium
        // kills one of them, which aborted closed-app library checks.
        if (Build.VERSION.SDK_INT >= 28)
            WebView.setDataDirectorySuffix("check");
        super.onCreate();
        startInForeground();
    }

    // JobScheduler binds this service; promoting it keeps Samsung from
    // freezing the check as soon as the screen is off.
    private void startInForeground() {
        NotificationManager manager = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
        if (Build.VERSION.SDK_INT >= 26 && manager != null && manager.getNotificationChannel(CHANNEL) == null) {
            NotificationChannel channel = new NotificationChannel(CHANNEL, "Library check", NotificationManager.IMPORTANCE_LOW);
            channel.setShowBadge(false);
            manager.createNotificationChannel(channel);
        }
        Intent open = getPackageManager().getLaunchIntentForPackage(getPackageName());
        PendingIntent tap = null;
        if (open != null) {
            open.addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP | Intent.FLAG_ACTIVITY_CLEAR_TOP);
            tap = PendingIntent.getActivity(this, 0, open, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
        }
        Notification.Builder builder = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(this, CHANNEL) : new Notification.Builder(this);
        builder.setSmallIcon(R.drawable.ic_notification)
            .setContentTitle("SCANCORE")
            .setContentText("Checking for new chapters")
            .setOngoing(true)
            .setShowWhen(false);
        if (tap != null) builder.setContentIntent(tap);
        Notification notification = builder.build();
        try {
            if (Build.VERSION.SDK_INT >= 29)
                startForeground(FOREGROUND_ID, notification, ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC);
            else
                startForeground(FOREGROUND_ID, notification);
        } catch (RuntimeException e) {
            // Still bound by the job: the check can run without the promotion.
        }
    }
}
