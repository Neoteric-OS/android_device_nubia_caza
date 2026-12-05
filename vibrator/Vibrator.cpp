/*
 * SPDX-FileCopyrightText: 2025 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "Vibrator.h"

#include <cutils/properties.h>
#include <inttypes.h>
#include <log/log.h>

#include <mutex>
#include <thread>

#include <unistd.h>

#include "aac_vibra_function.h"

#define RICHTAP_LIGHT_STRENGTH 79
#define RICHTAP_MEDIUM_STRENGTH 89
#define RICHTAP_STRONG_STRENGTH 99

static std::mutex sLock;
static bool sGainDirty = false;
static bool sPrebaked = false;

namespace aidl {
namespace android {
namespace hardware {
namespace vibrator {

Vibrator::Vibrator() {
    uint32_t deviceType = 0;

    int32_t ret = aac_vibra_init(&deviceType);
    if (ret) {
        ALOGE("AAC init failed: %d\n", ret);
        return;
    }

    aac_vibra_looper_start();

    ALOGI("AAC init success: %u\n", deviceType);
}

ndk::ScopedAStatus Vibrator::getCapabilities(int32_t* _aidl_return) {
    *_aidl_return = IVibrator::CAP_ON_CALLBACK | IVibrator::CAP_PERFORM_CALLBACK |
                    IVibrator::CAP_AMPLITUDE_CONTROL;

    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::off() {
    std::lock_guard<std::mutex> lock(sLock);
    if (sPrebaked) {
        sPrebaked = false;
        return ndk::ScopedAStatus::ok();
    }
    aac_vibra_looper_stopPerformHe();
    ALOGD("Vibrator stopped!");
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::on(int32_t timeoutMs,
                                const std::shared_ptr<IVibratorCallback>& callback) {
    std::lock_guard<std::mutex> lock(sLock);
    sPrebaked = false;

    int32_t ret = aac_vibra_looper_on(timeoutMs);
    if (ret < 0) {
        ALOGE("AAC on failed: %d\n", ret);
        return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_SERVICE_SPECIFIC));
    }

    if (callback != nullptr) {
        std::thread([=] {
            usleep(ret * 1000);
            callback->onComplete();
        }).detach();
    }

    return ndk::ScopedAStatus::ok();
}

#ifdef USE_RICHTAP_EFFECT_REMAP
std::optional<uint32_t> mapEffectToPrebakedId(Effect effect) {
    switch (effect) {
        case Effect::CLICK:
        case Effect::DOUBLE_CLICK:
        case Effect::TICK:
            return static_cast<uint32_t>(effect) + 0x1000;

        case Effect::THUD:
        case Effect::POP:
        case Effect::HEAVY_CLICK:
            return static_cast<uint32_t>(effect) + 0x3002;

        default:
            return std::nullopt;
    }
}
#endif

ndk::ScopedAStatus Vibrator::perform(Effect effect, EffectStrength es,
                                     const std::shared_ptr<IVibratorCallback>& callback,
                                     int32_t* _aidl_return) {
    int32_t strength;

    if (effect == Effect::CLICK) effect = Effect::HEAVY_CLICK;

    if (effect < Effect::CLICK || effect > Effect::HEAVY_CLICK)
        return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));

    switch (es) {
        case EffectStrength::LIGHT:
            strength = RICHTAP_LIGHT_STRENGTH;
            break;
        case EffectStrength::MEDIUM:
            strength = RICHTAP_MEDIUM_STRENGTH;
            break;
        case EffectStrength::STRONG:
            strength = RICHTAP_STRONG_STRENGTH;
            break;
        default:
            return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
    }

    std::lock_guard<std::mutex> lock(sLock);
    if (sGainDirty) {
        if (aac_vibra_setAmplitude(0xFF) == 0) {
            sGainDirty = false;
        } else {
            ALOGE("Failed to restore full gain before effect");
        }
    }

#ifdef USE_RICHTAP_EFFECT_REMAP
    auto mappedEffect = mapEffectToPrebakedId(effect);
    if (!mappedEffect.has_value()) {
        ALOGE("Unsupported effect: %d", static_cast<int>(effect));
        return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
    }

    ALOGD("Performing effect_id=0x%x (mapped from %d), strength=%d", mappedEffect.value(),
          static_cast<int>(effect), strength);

    int32_t ret = aac_vibra_looper_prebaked_effect(mappedEffect.value(), strength);
#else
    int32_t ret = aac_vibra_looper_prebaked_effect(static_cast<uint32_t>(effect), strength);
#endif
    if (ret < 0) {
        ALOGE("AAC perform failed: %d\n", ret);
        return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_SERVICE_SPECIFIC));
    }

    if (callback != nullptr) {
        std::thread([=] {
            usleep(ret * 1000);
            callback->onComplete();
        }).detach();
    }

    sPrebaked = true;
    *_aidl_return = ret;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getSupportedEffects(std::vector<Effect>* _aidl_return) {
    *_aidl_return = {Effect::CLICK, Effect::DOUBLE_CLICK, Effect::TICK,
                     Effect::THUD,  Effect::POP,          Effect::HEAVY_CLICK};

    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::setAmplitude(float amplitude) {
    std::lock_guard<std::mutex> lock(sLock);

    uint8_t tmp = (uint8_t)(amplitude * 0xff);

    sGainDirty = (tmp != 0xFF);

    int32_t ret = aac_vibra_setAmplitude(tmp);
    if (ret) {
        ALOGE("AAC set amplitude failed: %d\n", ret);
        return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_SERVICE_SPECIFIC));
    }

    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::setExternalControl(bool enabled __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getCompositionDelayMax(int32_t* maxDelayMs __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getCompositionSizeMax(int32_t* maxSize __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getSupportedPrimitives(
    std::vector<CompositePrimitive>* supported __unused) {
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getPrimitiveDuration(CompositePrimitive primitive __unused,
                                                  int32_t* durationMs __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::compose(const std::vector<CompositeEffect>& composite __unused,
                                     const std::shared_ptr<IVibratorCallback>& callback __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getSupportedAlwaysOnEffects(std::vector<Effect>* _aidl_return __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::alwaysOnEnable(int32_t id __unused, Effect effect __unused,
                                            EffectStrength strength __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::alwaysOnDisable(int32_t id __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getResonantFrequency(float* resonantFreqHz __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getQFactor(float* qFactor __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getFrequencyResolution(float* freqResolutionHz __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getFrequencyMinimum(float* freqMinimumHz __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getBandwidthAmplitudeMap(std::vector<float>* _aidl_return __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getPwlePrimitiveDurationMax(int32_t* durationMs __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getPwleCompositionSizeMax(int32_t* maxSize __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::getSupportedBraking(std::vector<Braking>* supported __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

ndk::ScopedAStatus Vibrator::composePwle(const std::vector<PrimitivePwle>& composite __unused,
                                         const std::shared_ptr<IVibratorCallback>& callback __unused) {
    return ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_UNSUPPORTED_OPERATION));
}

}  // namespace vibrator
}  // namespace hardware
}  // namespace android
}  // namespace aidl

namespace aidl {
namespace vendor {
namespace aac {
namespace hardware {
namespace richtap {
namespace vibrator {

static ndk::ScopedAStatus notify(const std::shared_ptr<IRichtapCallback>& callback, int32_t ret) {
    if (callback != nullptr) callback->onCallback(ret);
    return ret < 0 ? ndk::ScopedAStatus(AStatus_fromExceptionCode(EX_SERVICE_SPECIFIC))
                   : ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus RichtapVibrator::init(const std::shared_ptr<IRichtapCallback>& callback) {
    return notify(callback, 0);
}

ndk::ScopedAStatus RichtapVibrator::setDynamicScale(
        int32_t scale, const std::shared_ptr<IRichtapCallback>& callback) {
    return notify(callback, aac_vibra_dynamic_scale(scale));
}

ndk::ScopedAStatus RichtapVibrator::setF0(int32_t f0,
                                          const std::shared_ptr<IRichtapCallback>& callback) {
    return notify(callback, aac_vibra_setting_f0(f0));
}

ndk::ScopedAStatus RichtapVibrator::stop(const std::shared_ptr<IRichtapCallback>& callback) {
    std::lock_guard<std::mutex> lock(sLock);
    sPrebaked = false;
    aac_vibra_looper_stopPerformHe();
    return notify(callback, 0);
}

ndk::ScopedAStatus RichtapVibrator::setAmplitude(
        int32_t amplitude, const std::shared_ptr<IRichtapCallback>& callback) {
    std::lock_guard<std::mutex> lock(sLock);
    int32_t ret = aac_vibra_setAmplitude(amplitude);
    if (ret == 0) sGainDirty = amplitude != 0xFF;
    return notify(callback, ret);
}

ndk::ScopedAStatus RichtapVibrator::performHeParam(
        int32_t interval, int32_t amplitude, int32_t freq,
        const std::shared_ptr<IRichtapCallback>& callback) {
    return notify(callback, aac_vibra_looper_performParam(interval, amplitude, freq) ? 0 : -1);
}

ndk::ScopedAStatus RichtapVibrator::off(const std::shared_ptr<IRichtapCallback>& callback) {
    std::lock_guard<std::mutex> lock(sLock);
    if (sPrebaked) {
        sPrebaked = false;
        return notify(callback, 0);
    }
    aac_vibra_looper_stopPerformHe();
    return notify(callback, 0);
}

ndk::ScopedAStatus RichtapVibrator::on(int32_t timeoutMs,
                                       const std::shared_ptr<IRichtapCallback>& callback) {
    std::lock_guard<std::mutex> lock(sLock);
    sPrebaked = false;
    return notify(callback, aac_vibra_looper_on(timeoutMs));
}

ndk::ScopedAStatus RichtapVibrator::perform(int32_t effectId, int8_t strength,
                                            const std::shared_ptr<IRichtapCallback>& callback,
                                            int32_t* _aidl_return) {
    std::lock_guard<std::mutex> lock(sLock);
    *_aidl_return = aac_vibra_looper_prebaked_effect(effectId, strength);
    if (*_aidl_return >= 0) sPrebaked = true;
    return notify(callback, *_aidl_return);
}

ndk::ScopedAStatus RichtapVibrator::performEnvelope(
        const std::vector<int32_t>& envInfo, bool fastFlag,
        const std::shared_ptr<IRichtapCallback>& callback) {
    return notify(callback, aac_vibra_looper_envelope(envInfo.data(), envInfo.size(), fastFlag));
}

ndk::ScopedAStatus RichtapVibrator::performRtp(const ndk::ScopedFileDescriptor& hdl,
                                               const std::shared_ptr<IRichtapCallback>& callback) {
    return notify(callback, aac_vibra_looper_rtp(dup(hdl.get())));
}

ndk::ScopedAStatus RichtapVibrator::performHe(int32_t looper, int32_t interval, int32_t amplitude,
                                              int32_t freq, const std::vector<int32_t>& he,
                                              const std::shared_ptr<IRichtapCallback>& callback) {
    std::lock_guard<std::mutex> lock(sLock);
    int32_t ret = aac_vibra_looper_post(he.data(), he.size(), interval, looper, amplitude, freq);
    if (ret >= 0) sPrebaked = true;
    return notify(callback, ret);
}

ndk::ScopedAStatus RichtapVibrator::setHapticParam(
        const std::vector<int32_t>& data __unused, int32_t length __unused,
        const std::shared_ptr<IRichtapCallback>& callback) {
    return notify(callback, 0);
}

}  // namespace vibrator
}  // namespace richtap
}  // namespace hardware
}  // namespace aac
}  // namespace vendor
}  // namespace aidl
