// SPDX-License-Identifier: GPL-2.0-only
/*
 * Machine driver for Samsung Galaxy Tab 2 10.1 audio (samsung,espresso-wm1811):
 * WM1811 codec (wm8994-codec, DAI wm8994-aif1) on McBSP3, I2S.
 * Based on sound/soc/samsung/midas_wm1811.c and the stock omap_wm8994.c.
 *
 * Copyright (C) 2018 Simon Shields <simon@lineageos.org> (midas_wm1811.c)
 * Copyright (C) 2020 Samsung Electronics Co., Ltd. (midas_wm1811.c)
 * Copyright (c) 2009 Samsung Electronics Co. Ltd (omap_wm8994.c)
 * Copyright 2026 Minison434 (this driver)
 */
#include <linux/err.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>

#include "../codec/wm8994.h"	/* WM8994_SYSCLK_*, WM8994_FLL1, WM8994_FLL_SRC_MCLK1 */

#define ESPRESSO_MCLK1_RATE	26000000	/* MCLK1 = 26 MHz, gated by GPIO101 */
#define ESPRESSO_MCLK2_RATE	32768		/* MCLK2 = twl6032 clk32kaudio, idle */
#define ESPRESSO_DAIFMT		(SND_SOC_DAIFMT_I2S | SND_SOC_DAIFMT_NB_NF | \
				 SND_SOC_DAIFMT_CBP_CFP)

/* McBSP3 in the kernel tree: the node has no phandle, so use the path */
#define ESPRESSO_MCBSP_PATH	"/ocp/interconnect@40100000/segment@0/target-module@26000/mcbsp@0"

/* Volume limits: speaker no louder than 0 dB (stock 61 / 6) */
#define ESPRESSO_SPK_VOLUME_MAX		57
#define ESPRESSO_SPK_BOOST_VOLUME_MAX	4

/* Last rate from hw_params: PREPARE without hw_params starts the FLL with it */
static unsigned int espresso_fll1_rate;

static int espresso_start_fll1(struct snd_soc_pcm_runtime *rtd, unsigned int rate)
{
	struct snd_soc_dai *codec_dai = snd_soc_rtd_to_codec(rtd, 0);
	int ret;

	ret = snd_soc_dai_set_pll(codec_dai, WM8994_FLL1, WM8994_FLL_SRC_MCLK1,
				  ESPRESSO_MCLK1_RATE, rate * 256);
	if (ret < 0) {
		dev_err(codec_dai->dev, "FLL1 failed to start: %d\n", ret);
		return ret;
	}

	ret = snd_soc_dai_set_sysclk(codec_dai, WM8994_SYSCLK_FLL1, rate * 256,
				     SND_SOC_CLOCK_IN);
	if (ret < 0)
		dev_err(codec_dai->dev, "failed to switch SYSCLK to FLL1: %d\n", ret);

	return ret;
}

/* Idle: SYSCLK on MCLK2, FLL stopped */
static int espresso_stop_fll1(struct snd_soc_pcm_runtime *rtd)
{
	struct snd_soc_card *card = rtd->card;
	struct snd_soc_dai *codec_dai = snd_soc_rtd_to_codec(rtd, 0);
	int ret;

	ret = snd_soc_dai_set_sysclk(codec_dai, WM8994_SYSCLK_MCLK2,
				     ESPRESSO_MCLK2_RATE, SND_SOC_CLOCK_IN);
	if (ret < 0) {
		dev_err(card->dev, "failed to switch SYSCLK to MCLK2: %d\n", ret);
		return ret;
	}

	ret = snd_soc_dai_set_pll(codec_dai, WM8994_FLL1, 0, 0, 0);
	if (ret < 0)
		dev_err(card->dev, "failed to stop FLL1: %d\n", ret);

	return ret;
}

static int espresso_hw_params(struct snd_pcm_substream *substream,
			      struct snd_pcm_hw_params *params)
{
	struct snd_soc_pcm_runtime *rtd = snd_soc_substream_to_rtd(substream);

	espresso_fll1_rate = params_rate(params);

	return espresso_start_fll1(rtd, espresso_fll1_rate);
}

static const struct snd_soc_ops espresso_ops = {
	.hw_params = espresso_hw_params,
};

static int espresso_set_bias_level(struct snd_soc_card *card,
				   struct snd_soc_dapm_context *dapm,
				   enum snd_soc_bias_level level)
{
	struct snd_soc_pcm_runtime *rtd = snd_soc_get_pcm_runtime(card,
						  &card->dai_link[0]);
	struct snd_soc_dai *aif1_dai = snd_soc_rtd_to_codec(rtd, 0);

	if (snd_soc_dapm_to_dev(dapm) != aif1_dai->dev)
		return 0;

	switch (level) {
	case SND_SOC_BIAS_STANDBY:
		return espresso_stop_fll1(rtd);
	case SND_SOC_BIAS_PREPARE:
		/* Stream without hw_params (after STANDBY): FLL at the last rate */
		if (espresso_fll1_rate)
			return espresso_start_fll1(rtd, espresso_fll1_rate);
		break;
	default:
		break;
	}

	return 0;
}

/* Routes as in omap_wm8994.c: speaker, headphones, main and headset microphone */
static const struct snd_soc_dapm_widget espresso_dapm_widgets[] = {
	SND_SOC_DAPM_HP("HP", NULL),
	SND_SOC_DAPM_SPK("SPK", NULL),
	SND_SOC_DAPM_MIC("Main Mic", NULL),
	SND_SOC_DAPM_MIC("Headset Mic", NULL),
};

static const struct snd_soc_dapm_route espresso_dapm_routes[] = {
	{ "SPK", NULL, "SPKOUTLN" },
	{ "SPK", NULL, "SPKOUTLP" },
	{ "SPK", NULL, "SPKOUTRN" },
	{ "SPK", NULL, "SPKOUTRP" },
	{ "HP", NULL, "HPOUT1L" },
	{ "HP", NULL, "HPOUT1R" },
	{ "IN1LP", NULL, "Main Mic" },
	{ "IN1LN", NULL, "Main Mic" },
	{ "IN1RP", NULL, "Headset Mic" },
	{ "IN1RN", NULL, "Headset Mic" },
};

/* Output and input switches for UCM: "SPK Switch", "HP Switch", ... */
static const struct snd_kcontrol_new espresso_controls[] = {
	SOC_DAPM_PIN_SWITCH("HP"),
	SOC_DAPM_PIN_SWITCH("SPK"),
	SOC_DAPM_PIN_SWITCH("Main Mic"),
	SOC_DAPM_PIN_SWITCH("Headset Mic"),
};

SND_SOC_DAILINK_DEFS(hifi,
	DAILINK_COMP_ARRAY(COMP_EMPTY()),
	DAILINK_COMP_ARRAY(COMP_CODEC(NULL, "wm8994-aif1")),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

static struct snd_soc_dai_link espresso_dai[] = {
	{
		.name = "MCBSP AIF1",
		.stream_name = "HIFI MCBSP Tx/RX",
		.ops = &espresso_ops,
		.dai_fmt = ESPRESSO_DAIFMT,
		SND_SOC_DAILINK_REG(hifi),
	},
};

static int espresso_late_probe(struct snd_soc_card *card)
{
	struct snd_soc_pcm_runtime *rtd = snd_soc_get_pcm_runtime(card,
							&card->dai_link[0]);
	struct snd_soc_dai *codec_dai = snd_soc_rtd_to_codec(rtd, 0);
	int ret;

	/* Initial SYSCLK from MCLK2, as in midas */
	ret = snd_soc_dai_set_sysclk(codec_dai, WM8994_SYSCLK_MCLK2,
				     ESPRESSO_MCLK2_RATE, SND_SOC_CLOCK_IN);
	if (ret < 0) {
		dev_err(card->dev, "failed to switch SYSCLK to MCLK2: %d\n", ret);
		return ret;
	}

	ret = snd_soc_limit_volume(card, "Speaker Volume", ESPRESSO_SPK_VOLUME_MAX);
	if (ret < 0) {
		dev_err(card->dev, "Speaker Volume limit: %d\n", ret);
		return ret;
	}

	ret = snd_soc_limit_volume(card, "Speaker Boost Volume",
				   ESPRESSO_SPK_BOOST_VOLUME_MAX);
	if (ret < 0)
		dev_err(card->dev, "Speaker Boost Volume limit: %d\n", ret);

	return ret;
}

static struct snd_soc_card espresso_card = {
	.name = "espresso-wm1811",
	.driver_name = "espresso-wm1811",
	.owner = THIS_MODULE,
	.dai_link = espresso_dai,
	.num_links = ARRAY_SIZE(espresso_dai),
	.controls = espresso_controls,
	.num_controls = ARRAY_SIZE(espresso_controls),
	.dapm_widgets = espresso_dapm_widgets,
	.num_dapm_widgets = ARRAY_SIZE(espresso_dapm_widgets),
	.dapm_routes = espresso_dapm_routes,
	.num_dapm_routes = ARRAY_SIZE(espresso_dapm_routes),
	.set_bias_level = espresso_set_bias_level,
	.late_probe = espresso_late_probe,
};

static int espresso_probe(struct platform_device *pdev)
{
	struct device_node *cpu_node, *codec_node;
	struct gpio_desc *ear_gnd;
	int ret;

	/* Keep EAR_GND_SEL (gpio171) at 0 */
	ear_gnd = devm_gpiod_get_optional(&pdev->dev, "ear-gnd", GPIOD_OUT_LOW);
	if (IS_ERR(ear_gnd))
		return dev_err_probe(&pdev->dev, PTR_ERR(ear_gnd),
				     "ear-gnd gpio\n");

	cpu_node = of_find_node_by_path(ESPRESSO_MCBSP_PATH);
	if (!cpu_node)
		return dev_err_probe(&pdev->dev, -EINVAL,
				     "no McBSP3 node: %s\n", ESPRESSO_MCBSP_PATH);

	codec_node = of_parse_phandle(pdev->dev.of_node, "samsung,codec", 0);
	if (!codec_node) {
		of_node_put(cpu_node);
		return dev_err_probe(&pdev->dev, -EINVAL,
				     "no samsung,codec in the sound node\n");
	}

	espresso_dai[0].cpus->of_node = cpu_node;
	espresso_dai[0].platforms->of_node = cpu_node;
	espresso_dai[0].codecs->of_node = codec_node;

	espresso_card.dev = &pdev->dev;
	ret = devm_snd_soc_register_card(&pdev->dev, &espresso_card);
	if (ret < 0) {
		of_node_put(codec_node);
		of_node_put(cpu_node);
		return dev_err_probe(&pdev->dev, ret, "card registration\n");
	}

	return 0;
}

static const struct of_device_id espresso_of_match[] = {
	{ .compatible = "samsung,espresso-wm1811" },
	{ }
};
MODULE_DEVICE_TABLE(of, espresso_of_match);

static struct platform_driver espresso_driver = {
	.driver = {
		.name = "espresso-wm1811",
		.of_match_table = espresso_of_match,
	},
	.probe = espresso_probe,
};
module_platform_driver(espresso_driver);

MODULE_DESCRIPTION("ASoC machine driver for Samsung Galaxy Tab 2 10.1 (WM1811, McBSP3)");
MODULE_LICENSE("GPL");
