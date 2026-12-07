# Linux 6.6 Kernel for Samsung Galaxy A22 5G (SM-A226B / a22x)

Ported MediaTek MT6833 Linux `6.6.50` kernel for **Samsung Galaxy A22 5G (`SM-A226B` / `a22x`)**.

## Key Hardware & Bringup Fixes Included
- **Display & Touch**: MT6833 panel drivers (`nt36672c`, `hx83112f`, `ili7807s`, `ft8722`) and Novatek `NT36528` SPI touchscreen (`nt36528_tp`).
- **GPU (Mali-G57 / MT6833)**: `gpufreq_mt6833` `CLOCK_SUB` safe PLL parking without MCUPM FHCTL dependency, plus r49p1 Mali OOT support.
- **Battery & Fuel Gauge**: `mt6359p-gauge` PMIC AUXADC IIO channel restoration when DTBO `bat_gm30` overrides `io-channels`.
- **Audio**: `snd-soc-sipa` (`sia8109`) DT compatibility (`si,sia81xx_*` & `sia81xx_gpio` pinctrl fallback) and `mt6833-mt6359p` external speaker amp hook (`sipa_ext_amp_enable`).
- **Camera**: `imgsensor` `W1*` sensor power sequences (`imgsensor_pwr_seq.c`) and DT `cam*_pin_*` fallback (`imgsensor_hw.c`).

## How to Build
Requires `clang`/`lld`/`llvm` (`LLVM=1`):

```bash
./build_a22x.sh a22x_defconfig
./build_a22x.sh Image.gz modules
```

Output:
- Kernel: `OUT/arch/arm64/boot/Image.gz`
- Modules: `OUT/` & `kernel/kernel_device_modules-6.6/` (`*.ko`)
