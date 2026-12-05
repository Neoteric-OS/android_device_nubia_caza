/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings

import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.os.UserHandle
import android.util.Log
import android.view.KeyEvent
import com.android.internal.os.DeviceKeyHandler
import java.io.File
import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.concurrent.thread
import org.lineageos.settings.slider.SliderReceiver

class KeyHandler(private val context: Context) : DeviceKeyHandler {

    init {
        thread(name = TAG, isDaemon = true) {
            runCatching(::readSlider).onFailure { Log.e(TAG, "Slider reader died", it) }
        }
    }

    override fun handleKeyEvent(event: KeyEvent): KeyEvent = event

    private fun readSlider() {
        val node =
            File(SLIDER_INPUT_DIR)
                .listFiles()
                ?.firstNotNullOfOrNull { dir -> dir.list()?.firstOrNull { it.startsWith("event") } }
                ?: run {
                    Log.e(TAG, "No input device under $SLIDER_INPUT_DIR")
                    return
                }

        val event = ByteBuffer.allocate(INPUT_EVENT_SIZE).order(ByteOrder.nativeOrder())
        File("/dev/input/$node").inputStream().use { input ->
            while (input.readNBytes(event.array(), 0, INPUT_EVENT_SIZE) == INPUT_EVENT_SIZE) {
                if (event.getShort(16).toInt() == EV_ABS && event.getShort(18).toInt() == ABS_MISC) {
                    notifySlider(event.getInt(20))
                }
            }
        }
    }

    private fun notifySlider(state: Int) {
        runCatching {
                context.sendBroadcastAsUser(
                    Intent(SliderReceiver.ACTION_SLIDER_CHANGED)
                        .setComponent(ComponentName(PACKAGE, RECEIVER))
                        .addFlags(Intent.FLAG_RECEIVER_FOREGROUND)
                        .putExtra(SliderReceiver.EXTRA_STATE, state),
                    UserHandle.SYSTEM,
                )
            }
            .onFailure { Log.e(TAG, "Failed to notify slider state $state", it) }
    }

    private companion object {
        const val TAG = "NubiaSlider"
        const val PACKAGE = "org.lineageos.settings"
        val RECEIVER: String = SliderReceiver::class.java.name

        const val SLIDER_INPUT_DIR = "/sys/devices/platform/soc/soc:gpio_keys_nubia/input"

        // struct input_event on arm64: timeval (16), type (2), code (2), value (4)
        const val INPUT_EVENT_SIZE = 24
        const val EV_ABS = 0x03
        const val ABS_MISC = 0x28
    }
}
