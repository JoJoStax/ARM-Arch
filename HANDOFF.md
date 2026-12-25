# Antigravity Handoff — `TB373FU` (`ARM-Arch`)

Everything below is the verified live state on the tablet as of **2026-12-25**.

## Live System
- **Device:** Lenovo Idea Tab Pro (`TB373FU`, Dimensity 8300 / `mt6897`, 12 GiB RAM, UFS `sdc`)
- **OS:** Bare-metal **Arch Linux ARM (`aarch64`)** on **`slot _b`** (`sdc83`, `147.38 GiB` `btrfs`, subvol `buntos-full`, `noatime,compress=zstd:1`)
- **Dual-boot:** **Android (`slot _a`)** kept safe with **`80.00 GiB` `userdata`** (`sdc80`, will factory-reset once on first Android boot after shrink). Desktop shortcut `Reboot to Android` runs `sudo /usr/local/sbin/boot-android`.
- **Kernel:** `7.2.12-tb375fc-1` (`buntos-TB375FC` + `mt6897-lenovo-tb373fu.dtb`, `boot-menu.img` flashed to `boot_b` with static Rust `buntos-recovery` Volume-Down boot menu).
- **Boot safety:** `buntos-slot-keep` is **not** installed and `keep-slot` in `initramfs/init` is disabled — LK's automatic A/B fallback to Android on failure is preserved.

## Verified Working Hardware
- **Display:** `mediatek-drm` `card1-DSI-1` (`2944×1840`, native integer `2×` Wayland scale) + `card1-DP-1`.
- **GPU:** `panthor` **Mali-G615 MC6** — OpenGL + **Vulkan `1.4.363`** (`panvk`, Mesa `26.3.3`, `PAN_I_WANT_A_BROKEN_VULKAN_DRIVER=1`). `gpu-tune.service` sets `min_freq=542 MHz`, `max_freq=1400 MHz`, `polling_interval=10 ms`.
- **Touch & Stylus:** `Novatek NT36532 Touchscreen` (`event4`) + `Novatek NT36532 Stylus` (`event5`) + `Pogo Keyboard Mode Switch` (`event3`).
- **USB-C Dock / Host:** `tcpci_mt6375` + `buntos-usb-host-watch.service` + `/etc/modules-load.d/usb-host.conf` (`xhci-mtk-hcd`, `xhci-plat-hcd`, `usbhid`, `hid-generic`). Verified with hub, Logitech mouse/keyboard, and ASIX `AX88179A` Ethernet.
- **Wi-Fi:** `mt7921soc` (`2.4 GHz` + `5 GHz`). *(Note: `buntos.lk_bootmode=8` off-mode USB charging skips `connsys` firmware; reboot normally to `bootmode=0`.)*
- **Bluetooth:** `btmtkbeif` + `bluez`/`bluez-utils`/`bluedevil`.
- **Audio:** Quad `aw88395` speakers (`TB375FC` ALSA UCM2 + WirePlumber, `speakers-unmute` sets `Amp0–3 = 600/720`). PipeWire/WirePlumber/`pipewire-pulse` are managed by **`systemd --user` only** (do not double-launch in `start-tablet-plasma`).
- **Desktop & Apps:** KDE Plasma `6.8.4` (`kwin_wayland`, `blurEnabled=false`, `contrastEnabled=false`, `AnimationDurationFactor=0.5`, `XDG_MENU_PREFIX=plasma-`, `org_kde_powerdevil`, `plasma-keyboard`), `cachyos-pi` (with passwordless Polkit rule), `paru v2.2.1`, Discover + Flathub, `gamescope 3.17.4`, `gamemode 1.8.2`, `firefox`, `konsole`, `dolphin`.
- **x86/x86_64 Emulation:** `Box64 arm64 v0.4.5 1ae1ea7` built natively with `ARM_DYNAREC=ON` + `BOX32` enabled, installed to `/usr/local/bin/box64` with `/etc/binfmt.d/box64.conf` and `/etc/binfmt.d/box32.conf` active (`systemd-binfmt` restarted).
- **Tuning:** `/etc/sysctl.d/99-cachyos-tablet.conf`, `kyber` I/O scheduler on `sdc`, `fstrim.timer`, `/etc/makepkg.conf` (`-j8`, `-march=native -O3`, `!debug`).

## Backups on Host PC (Do Not Delete)
- `/home/jojo/tablet-backup-HA2FLZ3X/` (user Downloads/PDFs incl. `No name.pdf`, plus `partitions/` calibration/stock/GPT backups)
- `/home/jojo/tablet-fw/buntos-slot-b/` (`boot-menu.img`, `boot-display.img`, `boot-rescue.img`, `vbmeta_b_disabled.img`)
- Never touch `nvram`, `nvdata`, `persist`, `protect1`, `protect2`, `lk_a`, `lk_b`, `vbmeta_a`, or `super`.

## Good Next Steps
1. Install `x86_64` Steam + test launching a lightweight game / Proton under `Box64` (or build `FEX-Emu` for comparison).
2. Optional: enable `CONFIG_ZRAM` and `CONFIG_NET_SCH_CAKE` on the next kernel rebuild.
3. Optional: test USB-C DisplayPort output (`card1-DP-1`) and VA-API VP9 decoder (`bsp/lenovo-tb375fc/vaapi/`).
