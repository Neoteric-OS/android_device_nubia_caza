/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.slider

import android.content.Intent
import android.os.Bundle
import androidx.preference.ListPreference
import androidx.preference.Preference
import com.android.settingslib.widget.SettingsBasePreferenceFragment
import org.lineageos.settings.R

class SliderFragment : SettingsBasePreferenceFragment(), Preference.OnPreferenceChangeListener {

    override fun onCreatePreferences(savedInstanceState: Bundle?, rootKey: String?) {
        preferenceManager.setStorageDeviceProtected()
        addPreferencesFromResource(R.xml.slider_preferences)

        val pm = requireContext().packageManager
        val apps =
            pm.queryIntentActivities(
                    Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER),
                    0,
                )
                .distinctBy { it.activityInfo.packageName }
                .map { it.loadLabel(pm).toString() to it.activityInfo.packageName }
                .sortedBy { it.first.lowercase() }
        findPreference<ListPreference>(SliderSettings.KEY_APP)!!.apply {
            entries = apps.map { it.first }.toTypedArray()
            entryValues = apps.map { it.second }.toTypedArray()
        }

        findPreference<ListPreference>(SliderSettings.KEY_ACTION)!!.apply {
            onPreferenceChangeListener = this@SliderFragment
            updateVisibility(value)
        }
    }

    override fun onPreferenceChange(preference: Preference, newValue: Any): Boolean {
        updateVisibility(newValue as String)
        return true
    }

    private fun updateVisibility(action: String?) {
        mapOf(
                SliderSettings.KEY_APP to "1",
                SliderSettings.KEY_RINGER to "3",
                SliderSettings.KEY_RINGER_DIALOG to "3",
                SliderSettings.KEY_DND to "5",
            )
            .forEach { (key, value) -> findPreference<Preference>(key)?.isVisible = action == value }
    }
}
