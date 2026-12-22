# SSV6051 / SSV6051P firmware for the P281-family cards

The MXQ/P282 hardware probe reported SDIO `3030:3030`. The P281 image builds
the matching SSV6051 driver from pinned source with its own kernel. The driver
requires two separate firmware files. Their redistribution terms have not
been established, so the preview image does not contain either file.

With the games partition (the `ZYPEROS` volume) mounted on a computer, put
copies of the following files in `Firmware/ssv6051/` on that volume. The exact
versions tested by the startup script are from Armbian's firmware repository,
commit `89e12409938625191885ecf46b9e6bd908602cac`.

| File | SHA256 |
| --- | --- |
| [ssv6051-sw.bin](https://raw.githubusercontent.com/armbian/firmware/89e12409938625191885ecf46b9e6bd908602cac/ssv6051-sw.bin) | `1885f3ea51a62b0773893f0eb86cab406bfec112976e230b9052449f457cb982` |
| [ssv6051-wifi.cfg](https://raw.githubusercontent.com/armbian/firmware/89e12409938625191885ecf46b9e6bd908602cac/ssv6051-wifi.cfg) | `577deee45b88f49d447996053628d2033d02100bacf41654c62e83cca98777ec` |

At startup the image checks the files, creates the effective configuration in
RAM (changing its Android MAC file path to `.userdata/p281/ssv6051-mac` on
the games partition), and loads the module. It continues to prefer the adapter's
eFuse MAC. The kernel binds only the SSV6051 SDIO ID. The other P281-family
Wi-Fi adapters retain their existing support. If the pair is missing, the
launcher can still start, and a compatible USB Wi-Fi adapter can still work.

After starting on the box, `lsmod`, the kernel log and `ip link show wlan0`
can confirm driver binding before testing association. The actual MXQ radio
identification is confirmed. Association and wireless traffic still require a
physical test of this integrated driver.
