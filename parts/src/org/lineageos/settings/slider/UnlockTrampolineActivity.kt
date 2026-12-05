/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.slider

import android.app.Activity
import android.app.KeyguardManager
import android.content.Intent
import android.os.Bundle

class UnlockTrampolineActivity : Activity() {

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        val target =
            intent.getParcelableExtra(EXTRA_TARGET_INTENT, Intent::class.java) ?: return finish()

        getSystemService(KeyguardManager::class.java)!!.requestDismissKeyguard(
            this,
            object : KeyguardManager.KeyguardDismissCallback() {
                override fun onDismissSucceeded() {
                    startActivity(target.addFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP))
                    finish()
                }

                override fun onDismissCancelled() = finish()

                override fun onDismissError() = finish()
            },
        )
    }

    companion object {
        const val EXTRA_TARGET_INTENT = "extra_target_intent"
    }
}
