#!/bin/bash
set -e
TOP="$(cd "$(dirname "$0")" && pwd)"
K_SRC="$TOP/kernel-6.6"
DM_DIR="$TOP/kernel/kernel_device_modules-6.6"
OUT="$TOP/OUT"
export ARCH=arm64
export KERNEL_SRC="$K_SRC"
export LLVM=1
export ROOT_DIR="$TOP/kernel"
export KCONFIG_EXT_PREFIX=../kernel/kernel_device_modules-6.6/
export DEVICE_MODULES_REL_DIR=../kernel/kernel_device_modules-6.6
export GKI_DEVICE_MODULES_REL_DIR=../kernel/kernel_device_modules-6.6
export DEVICE_MODULES_PATH="$DM_DIR"
export GKI_DEVICE_MODULES_PATH="$DM_DIR"
LI="-I$DM_DIR/include -I$DM_DIR/drivers/misc/mediatek/include -I$DM_DIR/drivers/misc/mediatek/imgsensor/inc -I$DM_DIR/drivers/misc/mediatek/cam_cal/inc -I$K_SRC/arch/arm64/include -I$OUT/arch/arm64/include/generated -I$K_SRC/include -I$OUT/include -I$K_SRC/arch/arm64/include/uapi -I$OUT/arch/arm64/include/generated/uapi -I$K_SRC/include/uapi -I$OUT/include/generated/uapi -include $K_SRC/include/linux/compiler-version.h -include $K_SRC/include/linux/kconfig.h"
cd "$K_SRC"
make -j"$(nproc)" O="$OUT" ARCH=arm64 LLVM=1 LINUXINCLUDE="$LI" "$@"
