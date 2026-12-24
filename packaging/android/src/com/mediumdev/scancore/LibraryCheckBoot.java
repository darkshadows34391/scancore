package com.mediumdev.scancore;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

// JobScheduler restores persisted jobs after a restart, but Samsung One UI
// sometimes drops them. SCANCORE puts the library-check job back from the
// last schedule the app saved.
public final class LibraryCheckBoot extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent == null)
            return;
        String action = intent.getAction();
        if (Intent.ACTION_BOOT_COMPLETED.equals(action) || Intent.ACTION_MY_PACKAGE_REPLACED.equals(action))
            LibraryCheckJob.rescheduleFromPrefs(context);
    }
}
