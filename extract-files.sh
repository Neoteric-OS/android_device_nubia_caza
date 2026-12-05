#!/bin/bash
#
# Copyright (C) 2016 The CyanogenMod Project
# Copyright (C) 2017-2020 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

set -e

DEVICE=caza
VENDOR=nubia

# Load extract_utils and do some sanity checks
MY_DIR="${BASH_SOURCE%/*}"
if [[ ! -d "${MY_DIR}" ]]; then MY_DIR="${PWD}"; fi

ANDROID_ROOT="${MY_DIR}/../../.."

HELPER="${ANDROID_ROOT}/tools/extract-utils/extract_utils.sh"
if [ ! -f "${HELPER}" ]; then
    echo "Unable to find helper script at ${HELPER}"
    exit 1
fi
source "${HELPER}"

# Default to sanitizing the vendor folder before extraction
CLEAN_VENDOR=true

KANG=
SECTION=

while [ "${#}" -gt 0 ]; do
    case "${1}" in
    -n | --no-cleanup)
        CLEAN_VENDOR=false
        ;;
    -k | --kang)
        KANG="--kang"
        ;;
    -s | --section)
        SECTION="${2}"
        shift
        CLEAN_VENDOR=false
        ;;
    *)
        SRC="${1}"
        ;;
    esac
    shift
done

if [ -z "${SRC}" ]; then
    SRC="adb"
fi

function blob_fixup() {
    case "${1}" in
        system/priv-app/NubiaCamera/NubiaCamera.apk)
            apktool_patch "${2}" "${MY_DIR}/nubia-camera-patches" -r
            ;;
        vendor/bin/qcc-vendor | vendor/bin/qms | vendor/bin/xtra-daemon | vendor/lib64/libcne.so | vendor/lib64/libqcc_sdk.so | vendor/lib64/libqms_client.so)
            grep -q "libbinder_shim.so" "${2}" || "${PATCHELF}" --add-needed "libbinder_shim.so" "${2}"
            ;;
        system_ext/lib64/vendor.qti.hardware.qccsyshal@1.2-halimpl.so)
            "${PATCHELF}" --replace-needed "libprotobuf-cpp-full.so" "libprotobuf-cpp-full-21.7.so" "${2}"
            ;;
        vendor/bin/hw/vendor.qti.media.c2@1.0-service | vendor/bin/hw/vendor.qti.media.c2audio@1.0-service)
            perl -i -pe 's/\x00\x21\x80\x52/\x00\x22\x80\x52/g' "${2}"
            ;;
        system_ext/etc/seccomp_policy/tcmd.policy|vendor/etc/seccomp_policy/atfwd@2.0.policy|vendor/etc/seccomp_policy/c2audio.vendor.ext-arm64.policy|vendor/etc/seccomp_policy/codec2.vendor.ext-arm64.policy|vendor/etc/seccomp_policy/qti-systemd.policy)
            grep -q "lseek: 1" "${2}" || echo "lseek: 1" >> "${2}"
            ;;
        vendor/etc/wifi/wpa_supplicant_overlay.conf)
            sed -i 's/^driver_param="no_rrm=1"/driver_param="use_p2p_group_interface=1 no_rrm=1"/' "${2}"
            ;;
        vendor/lib64/hw/sensors.hal.tof.so)
            perl -i -pe 's/\x00input\x00/\x00fakei\x00/g' "${2}"
            ;;
        vendor/lib64/libVoiceSdk.so|vendor/lib64/libcapiv2uvvendor.so|vendor/lib64/liblistensoundmodel2vendor.so)
            "${PATCHELF}" --replace-needed "libtensorflowlite_c.so" "libtensorflowlite_c_vendor.so" "${2}"
            ;;
        vendor/lib64/libai_tflite.so | vendor/lib64/libin_display.so | vendor/lib64/libmfnr_network.so | vendor/lib64/libsky_seg_toning_320.so | vendor/lib64/libyuv_sr.so | vendor/lib64/libyuv_udc.so)
            "${PATCHELF}" --replace-needed "libtensorflowlite_gpu_jni.so" "libtensorflowlite_gpu_jni_oem.so" "${2}"
            ;;
        vendor/lib64/libNubiaImageAlgorithmVD.so)
            echo "Processing ${2} with newer patchelf..."
            "${PATCHELF}" --clear-symbol-version AHardwareBuffer_allocate "${2}"
            "${PATCHELF}" --clear-symbol-version AHardwareBuffer_describe "${2}"
            "${PATCHELF}" --clear-symbol-version AHardwareBuffer_lock "${2}"
            "${PATCHELF}" --clear-symbol-version AHardwareBuffer_release "${2}"
            "${PATCHELF}" --clear-symbol-version AHardwareBuffer_unlock "${2}"
            ;;
        vendor/lib64/libqcodec2_core.so)
            grep -q "libcodec2_shim.so" "${2}" || "${PATCHELF}" --add-needed "libcodec2_shim.so" "${2}"
            ;;
        vendor/lib64/vendor.libdpmframework.so)
            grep -q "libhidlbase_shim.so" "${2}" || "${PATCHELF}" --add-needed "libhidlbase_shim.so" "${2}"
            grep -q "libbinder_shim.so" "${2}" || "${PATCHELF}" --add-needed "libbinder_shim.so" "${2}"
            ;;
    esac
}

# Initialize the helper
setup_vendor "${DEVICE}" "${VENDOR}" "${ANDROID_ROOT}" false "${CLEAN_VENDOR}"

extract "${MY_DIR}/proprietary-files.txt" "${SRC}" "${KANG}" --section "${SECTION}"

"${MY_DIR}/setup-makefiles.sh"
