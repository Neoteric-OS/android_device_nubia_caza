/*
 * SPDX-FileCopyrightText: 2025 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <aidl/android/hardware/vibrator/BnVibrator.h>
#include <aidl/vendor/aac/hardware/richtap/vibrator/BnRichtapVibrator.h>

namespace aidl {
namespace android {
namespace hardware {
namespace vibrator {

class Vibrator : public BnVibrator {
  public:
    Vibrator();

    ndk::ScopedAStatus getCapabilities(int32_t* _aidl_return) override;
    ndk::ScopedAStatus off() override;
    ndk::ScopedAStatus on(int32_t timeoutMs,
                          const std::shared_ptr<IVibratorCallback>& callback) override;
    ndk::ScopedAStatus perform(Effect effect, EffectStrength strength,
                               const std::shared_ptr<IVibratorCallback>& callback,
                               int32_t* _aidl_return) override;
    ndk::ScopedAStatus getSupportedEffects(std::vector<Effect>* _aidl_return) override;
    ndk::ScopedAStatus setAmplitude(float amplitude) override;
    ndk::ScopedAStatus setExternalControl(bool enabled) override;
    ndk::ScopedAStatus getCompositionDelayMax(int32_t* maxDelayMs);
    ndk::ScopedAStatus getCompositionSizeMax(int32_t* maxSize);
    ndk::ScopedAStatus getSupportedPrimitives(std::vector<CompositePrimitive>* supported) override;
    ndk::ScopedAStatus getPrimitiveDuration(CompositePrimitive primitive,
                                            int32_t* durationMs) override;
    ndk::ScopedAStatus compose(const std::vector<CompositeEffect>& composite,
                               const std::shared_ptr<IVibratorCallback>& callback) override;
    ndk::ScopedAStatus getSupportedAlwaysOnEffects(std::vector<Effect>* _aidl_return) override;
    ndk::ScopedAStatus alwaysOnEnable(int32_t id, Effect effect, EffectStrength strength) override;
    ndk::ScopedAStatus alwaysOnDisable(int32_t id) override;
    ndk::ScopedAStatus getResonantFrequency(float* resonantFreqHz) override;
    ndk::ScopedAStatus getQFactor(float* qFactor) override;
    ndk::ScopedAStatus getFrequencyResolution(float* freqResolutionHz) override;
    ndk::ScopedAStatus getFrequencyMinimum(float* freqMinimumHz) override;
    ndk::ScopedAStatus getBandwidthAmplitudeMap(std::vector<float>* _aidl_return) override;
    ndk::ScopedAStatus getPwlePrimitiveDurationMax(int32_t* durationMs) override;
    ndk::ScopedAStatus getPwleCompositionSizeMax(int32_t* maxSize) override;
    ndk::ScopedAStatus getSupportedBraking(std::vector<Braking>* supported) override;
    ndk::ScopedAStatus composePwle(const std::vector<PrimitivePwle>& composite,
                                   const std::shared_ptr<IVibratorCallback>& callback) override;
};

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

class RichtapVibrator : public BnRichtapVibrator {
  public:
    ndk::ScopedAStatus init(const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus setDynamicScale(int32_t scale,
                                       const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus setF0(int32_t f0, const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus stop(const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus setAmplitude(int32_t amplitude,
                                    const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus performHeParam(int32_t interval, int32_t amplitude, int32_t freq,
                                      const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus off(const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus on(int32_t timeoutMs,
                          const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus perform(int32_t effectId, int8_t strength,
                               const std::shared_ptr<IRichtapCallback>& callback,
                               int32_t* _aidl_return) override;
    ndk::ScopedAStatus performEnvelope(const std::vector<int32_t>& envInfo, bool fastFlag,
                                       const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus performRtp(const ndk::ScopedFileDescriptor& hdl,
                                  const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus performHe(int32_t looper, int32_t interval, int32_t amplitude, int32_t freq,
                                 const std::vector<int32_t>& he,
                                 const std::shared_ptr<IRichtapCallback>& callback) override;
    ndk::ScopedAStatus setHapticParam(const std::vector<int32_t>& data, int32_t length,
                                      const std::shared_ptr<IRichtapCallback>& callback) override;
};

}  // namespace vibrator
}  // namespace richtap
}  // namespace hardware
}  // namespace aac
}  // namespace vendor
}  // namespace aidl
