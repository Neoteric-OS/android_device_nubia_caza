/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.slider

import android.content.Context
import android.content.SharedPreferences
import androidx.preference.PreferenceManager

object SliderSettings {
    const val KEY_ENABLE = "slider_enable"
    const val KEY_ACTION = "slider_action"
    const val KEY_APP = "slider_app"
    const val KEY_RINGER = "slider_ringer"
    const val KEY_RINGER_DIALOG = "slider_ringer_dialog"
    const val KEY_DND = "slider_dnd"
    const val KEY_VIBRATE = "slider_vibrate"
    const val KEY_SCREEN_OFF = "slider_screen_off"
    const val KEY_WAKE = "slider_wake"

    // Device protected so the slider works before the first unlock
    fun prefs(context: Context): SharedPreferences =
        PreferenceManager.getDefaultSharedPreferences(context.createDeviceProtectedStorageContext())
}
