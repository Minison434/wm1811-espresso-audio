# WM1811 audio for Samsung Galaxy Tab 2 10.1 on Linux 7.1

![Diagram: McBSP3 to WM1811 over I2S to the speakers, configured by a device tree overlay](docs/cover.png)

Sound through the WM1811 codec on a Galaxy Tab 2 10.1 (OMAP4430) running Linux 7.1: external kernel modules plus a device tree overlay, without reflashing the kernel.
For people who run mainline-based Linux on this tablet, or who want an example of adding a sound card this way.

[Russian version](README.ru.md)

## Warning, read first

- **Loud volume can damage the speakers.** The default is 39. Do not go above 51 unless you accept the risk. The driver only stops you at 57 (0 dB).
- **A wrong module or overlay can hang the boot or crash the kernel.** Load by hand first; enable autoload only after that works.
- **If the tablet hangs during boot:** hold the power button until it turns off and boot again. The service creates `/var/lib/espresso-audio.trying` before loading the modules and removes it only after success, so the next boot skips audio.
- **To turn autoload off:** `sudo systemctl disable espresso-audio.service`, then reboot.
- The flag only covers a failure while the service is running. It does not cover a hang that happens later (during playback or shutdown). It has not been tested with a real hang.
- Once, the first reboot after enabling the service ended in a black screen. The cause was not established (a shutdown hang was also suspected). A later boot loaded audio through the service successfully.
- postmarketOS only: if you boot a custom kernel image, installing packages can run `mkinitfs`, which with `flash_kernel_on_update=true` may overwrite the KERNEL partition with the stock image. Check your setting before `apk add`.

## Tested on

Exactly one device: **GT-P5110, OMAP4430, Linux 7.1.5, postmarketOS/Alpine armv7**.

The WM1811 and its relatives WM8994/WM8958 are used in other devices too, but the machine driver and the overlay are written for this board. It may be useful as an example elsewhere; we have not checked.

**About the names in this repository:** on the tested device the service and its directory had different names. They were renamed to `espresso-audio` for publication (and a few comments and messages were reworded). The renamed version builds from this repository without warnings (Linux 7.1.5, LLVM 22.1.8; symbol versions match our earlier build). **It has not been run on the device.**

## Status

| Feature | State |
|---|---|
| Speakers | Works. A test beep was heard from the speaker |
| 48000 Hz and 44100 Hz | Work. Measured rate from `hw_ptr`: 48015 and 44150 Hz |
| Video with sound, direct ALSA | Works by counters: mpv `--ao=alsa`, 720p30, 30 s, 0 dropped frames, A/V sync 0.1 to 0.3 ms. Picture and sound quality were not judged by ear |
| Autoload at boot | Worked, seen in the boot log (old service name) |
| Headphones | Not working or not verified: `alsaucm` enabled them without errors, but the speaker stayed on. The UCM file was changed afterwards to switch the speaker off explicitly; not re-tested. Never checked by ear |
| PulseAudio | Video played from an inactive session (another VT) got no sound: the sink stays suspended. Playback in the desktop session: not verified |
| Microphone | Not verified |
| Calls, Bluetooth audio | Not verified, not part of this project |
| Jack detection, buttons | Not implemented |

## How it works

In the tested kernel the sound core and the McBSP driver are built as modules, but the WM8994 family drivers are disabled and the device tree has no codec and no sound card. So:

```
 external modules                          overlay applied by espresso-ovl.ko
 wm8994 (MFD)                              pinmux for McBSP3 and codec GPIOs
 wm8994-regulator                          codec on I2C1, address 0x1a
 snd-soc-wm-hubs, snd-soc-wm8994           26 MHz MCLK1 (GPIO gate), supplies
 snd-soc-espresso-wm1811 (machine)  <----  "sound" node, McBSP3 enabled

 OMAP4 McBSP3  <-- I2S, codec is clock master -->  WM1811  -->  speakers / headphones
```

- **Why the overlay is loaded by a module:** the DTB lives next to the kernel on the boot partition. `espresso-ovl.ko` applies the overlay to the live tree with `of_overlay_fdt_apply()`, so nothing has to be reflashed. It cannot be unloaded; reboot to get rid of it.
- **Phandles:** the running DTB has no `__symbols__`, so the overlay refers to nodes by number. `dt/gen-dtso.sh` reads the numbers from your DTB. `scripts/load-audio.sh` compares them with the live tree before loading anything.
- **Load order** (`scripts/load-audio.sh`): check phandles, `snd-soc-omap-mcbsp`, `wm8994`, `wm8994-regulator`, `snd-soc-wm-hubs`, `snd-soc-wm8994`, `snd-soc-espresso-wm1811`, `espresso-ovl`, then wait for the card. It stops on an Oops or BUG in `dmesg`.
- **UCM** (`ucm2/`): switches the mixer routes between Speaker and Headphones. `load-audio.sh` only sets the volume, not the routes.
- **Volume:** `Speaker Volume` 39 by default (-18 dB), `Speaker Boost Volume` 0. 51 (-6 dB) is our recommended maximum and is not enforced. The driver limits are 57 and 4. UCM sets 39 again every time the Speaker device is enabled.

## Requirements

- Source tree of **the same kernel you run**, with the same config and `Module.symvers` (`CONFIG_MODVERSIONS` was on).
- Kernel options present in the tested config: `OF_OVERLAY`, `OF_DYNAMIC`, `REGMAP_I2C`, `REGMAP_IRQ`, `SND_SOC`, `SND_SOC_OMAP_MCBSP` (module), `REGULATOR_FIXED_VOLTAGE`, `COMMON_CLK`, `CLK_TWL`, `PINCTRL_SINGLE`. `MODULE_SIG_FORCE` must be off.
- Build machine: LLVM/clang (22.1.8 was used), make, `dtc` and `fdtget` (device-tree-compiler).
- Tablet: systemd, `alsa-utils` (`aplay`, `amixer`, `alsaucm`), `hexdump`.

## Install

1. On the tablet, save the DTB of the running kernel and copy it to the build machine:
   ```sh
   sudo cat /sys/firmware/fdt > running.dtb
   ```
   We used the DTB file the boot image was built from; reading it from `/sys/firmware/fdt` has not been tried.
2. Generate the overlay (required before the build, the header is not stored in git):
   ```sh
   sh dt/gen-dtso.sh running.dtb
   ```
   It prints four phandles in decimal. `scripts/load-audio.sh` expects `twl=177 gpio2=112 gpio4=117 gpio6=141` (hex `b1 70 75 8d`). If yours differ, put your values in hex into the four `check_ph` lines.
3. Build:
   ```sh
   make -C /path/to/linux-7.1.5 M=$PWD/modules ARCH=arm LLVM=1 modules
   ```
4. Copy `scripts/`, `modules/` (with the built `.ko`) and `ucm2/` to the tablet, then on the tablet:
   ```sh
   sudo mkdir -p /usr/local/lib/espresso-audio /usr/share/alsa/ucm2/conf.d
   sudo cp -r scripts modules /usr/local/lib/espresso-audio/
   sudo cp -r ucm2/espresso-wm1811 /usr/share/alsa/ucm2/conf.d/
   sudo cp scripts/espresso-audio.service /etc/systemd/system/
   sudo systemctl daemon-reload
   ```
5. Load once by hand:
   ```sh
   sudo sh /usr/local/lib/espresso-audio/scripts/load-audio.sh
   ```
6. Only if that worked, enable autoload:
   ```sh
   sudo systemctl enable espresso-audio.service
   ```

## Check

```sh
aplay -l                      # a card named espresso-wm1811
alsaucm -c espresso-wm1811 set _verb HiFi set _enadev Speaker
amixer -c 0 cget name='Speaker Volume'     # 39
speaker-test -D plughw:0,0 -c 2 -r 48000 -t sine -l 1
```

Replace `0` with the card number from `aplay -l` if it differs.

## Roll back

```sh
sudo systemctl disable espresso-audio.service
sudo rm /etc/systemd/system/espresso-audio.service
sudo rm -r /usr/local/lib/espresso-audio /usr/share/alsa/ucm2/conf.d/espresso-wm1811
sudo rm -f /var/lib/espresso-audio.trying
sudo systemctl daemon-reload
sudo reboot
```

The kernel and boot partition are not touched by these steps.

## Common problems

- **No sound after boot, service did not run.** The flag `/var/lib/espresso-audio.trying` is still there: the last attempt failed or did not finish (this includes an ordinary script error). Check `journalctl -u espresso-audio`, fix the cause, delete the flag.
- **`FLL1 failed to start: -16`** when switching from 48000 to 44100 Hz less than 5 seconds after playback. Wait and retry. The kernel log looks like this (on the tested device the last line was printed in Russian; it was translated for publication):
  ```
  wm8994-codec wm8994-codec: FLL1 is currently providing SYSCLK
  wm8994-codec wm8994-codec: ASoC error (-16): at snd_soc_dai_set_pll() on wm8994-aif1
  wm8994-codec wm8994-codec: FLL1 failed to start: -16
  ```
  It is not fixed.
- **`phandle ... (regenerate with dt/gen-dtso.sh)`**: the overlay was built for a different DTB. Repeat steps 2 and 3.
- **`No interrupt specified, no interrupts`** from `wm8994`: the overlay gives the codec no interrupt line. Sound plays with this message.
- **`insmod` fails with a version or symbol error**: the modules were built against a different kernel tree or config.

## License

Mixed: kernel code and everything linked with it is GPL-2.0, our scripts, UCM files and documentation are Apache-2.0. See [LICENSE](LICENSE), [NOTICE](NOTICE), [THIRD-PARTY.md](THIRD-PARTY.md).

Copyright 2026 Minison434. Made with Claude, an AI model by Anthropic. Not affiliated with or endorsed by Anthropic.
