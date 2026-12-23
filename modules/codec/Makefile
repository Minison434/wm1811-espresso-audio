# SPDX-License-Identifier: GPL-2.0-only
# WM8994/WM1811 codec and wm_hubs (kernel: sound/soc/codecs/Makefile, lines 412 and 421).
# CONFIG_SND_SOC_WM8994_MODULE: the codec is built as a module, as in Kconfig (wm8994.c has
# trace calls under #ifndef CONFIG_SND_SOC_WM8994_MODULE).
ccflags-y += -DCONFIG_SND_SOC_WM8994_MODULE
obj-m += snd-soc-wm-hubs.o snd-soc-wm8994.o
snd-soc-wm-hubs-y := wm_hubs.o
snd-soc-wm8994-y := wm8994.o wm8958-dsp2.o
