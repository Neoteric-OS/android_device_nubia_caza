/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.slider

import android.app.KeyguardManager
import android.app.NotificationManager
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.SharedPreferences
import android.media.AudioManager
import android.os.PowerManager
import android.os.ServiceManager
import android.os.SystemClock
import android.os.VibrationEffect
import android.os.Vibrator
import android.provider.Settings
import android.util.Log
import com.android.internal.statusbar.IStatusBarService
import com.android.internal.view.RotationPolicy

class SliderReceiver : BroadcastReceiver() {

    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action != ACTION_SLIDER_CHANGED) return

        val prefs = SliderSettings.prefs(context)
        if (!prefs.getBoolean(SliderSettings.KEY_ENABLE, false)) return

        val action = prefs.getString(SliderSettings.KEY_ACTION, null)?.toIntOrNull() ?: return
        val power = context.getSystemService(PowerManager::class.java)!!
        if (!power.isInteractive) {
            if (!prefs.getBoolean(SliderSettings.KEY_SCREEN_OFF, true)) return
            if (action == ACTION_APP || prefs.getBoolean(SliderSettings.KEY_WAKE, false)) {
                power.wakeUp(SystemClock.uptimeMillis(), PowerManager.WAKE_REASON_GESTURE, TAG)
            }
        }

        runCatching {
                when (action) {
                    ACTION_APP -> launchApp(context, prefs)
                    ACTION_FLASHLIGHT -> toggleFlashlight()
                    ACTION_RINGER -> changeRinger(context, prefs)
                    ACTION_ROTATION_LOCK ->
                        RotationPolicy.setRotationLock(
                            context,
                            !RotationPolicy.isRotationLocked(context),
                            TAG,
                        )
                    ACTION_DND -> toggleDnd(context, prefs)
                }
            }
            .onFailure { Log.e(TAG, "Failed to run slider action $action", it) }

        if (prefs.getBoolean(SliderSettings.KEY_VIBRATE, true)) {
            context
                .getSystemService(Vibrator::class.java)
                ?.vibrate(VibrationEffect.createPredefined(VibrationEffect.EFFECT_CLICK))
        }
    }

    private fun launchApp(context: Context, prefs: SharedPreferences) {
        val pkg = prefs.getString(SliderSettings.KEY_APP, null) ?: return
        val launch =
            context.packageManager.getLaunchIntentForPackage(pkg)?.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                ?: run {
                    Log.w(TAG, "No launch intent for $pkg")
                    return
                }
        val km = context.getSystemService(KeyguardManager::class.java)!!

        when {
            km.isKeyguardLocked ->
                context.startActivity(
                    Intent(context, UnlockTrampolineActivity::class.java)
                        .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                        .putExtra(UnlockTrampolineActivity.EXTRA_TARGET_INTENT, launch)
                )
            focusedPackage(context) == pkg ->
                context.startActivity(
                    Intent(Intent.ACTION_MAIN)
                        .addCategory(Intent.CATEGORY_HOME)
                        .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                )
            else -> context.startActivity(launch)
        }
    }

    @Suppress("DEPRECATION")
    private fun focusedPackage(context: Context): String? =
        context
            .getSystemService(android.app.ActivityManager::class.java)
            ?.getRunningTasks(1)
            ?.firstOrNull()
            ?.topActivity
            ?.packageName

    private fun toggleFlashlight() {
        IStatusBarService.Stub.asInterface(ServiceManager.getService(Context.STATUS_BAR_SERVICE))
            .toggleCameraFlash()
    }

    private fun changeRinger(context: Context, prefs: SharedPreferences) {
        val am = context.getSystemService(AudioManager::class.java)!!
        val current = am.ringerMode
        val mode =
            when (prefs.getString(SliderSettings.KEY_RINGER, null)?.toIntOrNull() ?: RINGER_VIBRATE) {
                RINGER_SILENT ->
                    if (current != AudioManager.RINGER_MODE_SILENT) AudioManager.RINGER_MODE_SILENT
                    else AudioManager.RINGER_MODE_NORMAL
                RINGER_CYCLE -> (current + 1) % 3
                else ->
                    if (current != AudioManager.RINGER_MODE_VIBRATE) AudioManager.RINGER_MODE_VIBRATE
                    else AudioManager.RINGER_MODE_NORMAL
            }
        am.ringerMode = mode
        if (prefs.getBoolean(SliderSettings.KEY_RINGER_DIALOG, false)) {
            am.adjustVolume(AudioManager.ADJUST_SAME, AudioManager.FLAG_SHOW_UI)
        }
    }

    private fun toggleDnd(context: Context, prefs: SharedPreferences) {
        val nm = context.getSystemService(NotificationManager::class.java)!!
        val filter =
            when (prefs.getString(SliderSettings.KEY_DND, null)?.toIntOrNull()) {
                Settings.Global.ZEN_MODE_IMPORTANT_INTERRUPTIONS ->
                    NotificationManager.INTERRUPTION_FILTER_PRIORITY
                Settings.Global.ZEN_MODE_ALARMS -> NotificationManager.INTERRUPTION_FILTER_ALARMS
                else -> NotificationManager.INTERRUPTION_FILTER_NONE
            }
        nm.setInterruptionFilter(
            if (nm.currentInterruptionFilter == filter) NotificationManager.INTERRUPTION_FILTER_ALL
            else filter
        )
    }

    companion object {
        const val ACTION_SLIDER_CHANGED = "org.lineageos.settings.slider.SLIDER_CHANGED"
        const val EXTRA_STATE = "state"

        private const val TAG = "NubiaSlider"

        private const val ACTION_APP = 1
        private const val ACTION_FLASHLIGHT = 2
        private const val ACTION_RINGER = 3
        private const val ACTION_ROTATION_LOCK = 4
        private const val ACTION_DND = 5

        private const val RINGER_VIBRATE = 1
        private const val RINGER_SILENT = 2
        private const val RINGER_CYCLE = 3
    }
}
