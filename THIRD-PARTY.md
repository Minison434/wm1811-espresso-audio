# Third-party code and sources

## Linux kernel 7.1.5 (unchanged files)

Source: https://git.kernel.org/pub/scm/linux/kernel/git/stable/linux.git , tag `v7.1.5`.
Every file below was compared byte for byte with that tag: **none of them is modified**, so there is no `patches/` directory.

| File here | Path in the kernel | License (SPDX) | Copyright / author | Changed |
|---|---|---|---|---|
| `modules/mfd/wm8994-core.c` | `drivers/mfd/wm8994-core.c` | GPL-2.0-or-later | Copyright 2009 Wolfson Microelectronics PLC.; Mark Brown | no |
| `modules/mfd/wm8994-irq.c` | `drivers/mfd/wm8994-irq.c` | GPL-2.0-or-later | Copyright 2010 Wolfson Microelectronics PLC.; Mark Brown | no |
| `modules/mfd/wm8994-regmap.c` | `drivers/mfd/wm8994-regmap.c` | GPL-2.0-or-later | Copyright 2011 Wolfson Microelectronics PLC.; Mark Brown | no |
| `modules/mfd/wm8994.h` | `drivers/mfd/wm8994.h` | GPL-2.0-or-later | Copyright 2011 Wolfson Microelectronics PLC.; Mark Brown | no |
| `modules/regulator/wm8994-regulator.c` | `drivers/regulator/wm8994-regulator.c` | GPL-2.0+ | Copyright 2009 Wolfson Microelectronics PLC.; Mark Brown | no |
| `modules/codec/wm8994.c` | `sound/soc/codecs/wm8994.c` | GPL-2.0-only | Copyright 2009-12 Wolfson Microelectronics plc; Mark Brown | no |
| `modules/codec/wm8994.h` | `sound/soc/codecs/wm8994.h` | GPL-2.0-only | see file and kernel history | no |
| `modules/codec/wm8993.h` | `sound/soc/codecs/wm8993.h` | GPL-2.0 | see file and kernel history | no |
| `modules/codec/wm8958-dsp2.c` | `sound/soc/codecs/wm8958-dsp2.c` | GPL-2.0-only | Copyright 2011 Wolfson Microelectronics plc; Mark Brown | no |
| `modules/codec/wm_hubs.c` | `sound/soc/codecs/wm_hubs.c` | GPL-2.0-only | Copyright 2009-12 Wolfson Microelectronics plc; Mark Brown | no |
| `modules/codec/wm_hubs.h` | `sound/soc/codecs/wm_hubs.h` | GPL-2.0-only | Copyright 2009 Wolfson Microelectronics plc; Mark Brown | no |

The `Makefile` files under `modules/` are new. They repeat the object lists from the kernel Makefiles so that the drivers build as external modules.

## Used as a reference (code written here)

`modules/machine/espresso-wm1811.c` was written following these drivers:

- `sound/soc/samsung/midas_wm1811.c` from Linux 7.1.5. SPDX GPL-2.0+. Copyright (C) 2018 Simon Shields, (C) 2020 Samsung Electronics Co., Ltd.
- `sound/soc/omap/omap_wm8994.c` from Samsung's GT-P5110 Android kernel. GPL version 2 or later. Copyright (c) 2009 Samsung Electronics Co. Ltd.
  Taken from it: audio routes, I2S format, 26 MHz MCLK1.

## Hardware values

Samsung GT-P5110 Android kernel, branch `gt-p5110_jb_opensource`:
https://github.com/Samsung-OSS-Kernels/android_kernel_samsung_omap4430/tree/gt-p5110_jb_opensource

No file from it is included. Values used in `dt/espresso-audio.dtso.in`:

| File in the Samsung kernel | License | Values |
|---|---|---|
| `arch/arm/mach-omap2/board-espresso10-muxset-r00.c` | GPL-2.0, Samsung Electronics | audio pin functions and modes, GPIO numbers |
| `arch/arm/mach-omap2/board-espresso10-pmic.c` | GPL-2.0, Samsung Electronics | codec I2C address, micbias `{0x2f, 0x29}`, LDO always driven, supply setup |
| `arch/arm/mach-omap2/mux44xx.h` | GPL-2.0, Texas Instruments | pad register offsets |

## Mixer settings

https://github.com/Unlegacy-Android/android_device_samsung_espresso , file `audio/tiny_hw_espresso10wifi.xml` (read at HEAD, December 2026).
The file we read starts without a license or copyright header. Only mixer control names and routing values were used in `ucm2/`; the file itself is not included.
The `ucm2/` files were not copied from alsa-ucm-conf.

## License texts

`LICENSES/GPL-2.0.txt` and `LICENSES/Apache-2.0.txt` are copied from the `LICENSES/` directory of Linux 7.1.5 (the SPDX usage notes at the top are removed).
