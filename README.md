# ARM-Arch *(working name)*

An open, community-driven **Arch Linux ARM (`aarch64`)** base for ARM tablets, handhelds, and laptops — bringing together:

- **Mainline Linux device bring-up** (starting with the **Lenovo Idea Tab Pro `TB373FU` / Dimensity 8300 `mt6897`** via [`blackmallangcow/buntos-TB375FC`](https://github.com/blackmallangcow/buntos-TB375FC))
- **CachyOS-inspired performance tuning & native `cachyos-pi` app store** (with `paru`, Flathub, and AppImages)
- **Valve SteamOS / Steam Frame (`deckard`) compatibility** & modern Wayland gaming stack (`gamescope`, `gamemode`, Mesa/PanVK Vulkan 1.4)
- **x86_64 Windows/Linux compatibility roadmap** (`FEX-Emu`, `Box64`, and `Proton`) plus a shared user-facing device/config repository so contributors can add overlays for their own ARM devices.

> **Contributing:** Device-specific configs, firmware extraction scripts, and bring-up notes live cleanly here without any personal secrets or proprietary blobs. PRs for additional ARM devices, `FEX-Emu`/`Box64`/`Proton` recipes, and Steam Frame (`deckard`) integration are very welcome!

## Reference Device: Lenovo Idea Tab Pro (`TB373FU`)

> **Note:** No proprietary firmware blobs, Wi-Fi credentials, MAC addresses, or partition backups are included. Use `devices/lenovo-tb373fu/scripts/extract-firmware.sh` to extract firmware read-only from your own tablet's `nvdata` and `super` (`vendor_a`) partitions.

## Hardware Status (Verified Live)

| Subsystem | Status | Driver / Details |
|---|---|---|
| Kernel | Working | `7.2.12-tb375fc-1` (`buntos-TB375FC`, `mt6897-lenovo-tb373fu.dtb`, `CONFIG_PREEMPT=y`) |
| Dual-boot | Working | Slot `_a`: Android (`80.00 GiB` `userdata`) · Slot `_b`: Arch ARM (`147.38 GiB` `btrfs`, subvol `buntos-full`) |
| Boot Menu | Working | Static Rust `buntos-recovery` embedded in `boot-menu.img` (hold **Volume Down** at boot) · LK A/B fallback to Android preserved (`keep-slot` disabled) |
| Display | Working | `mediatek-drm` + `panel-novatek-nt36532` (`card1-DSI-1`, `2944×1840`, native `2×` Wayland scale) + `card1-DP-1` |
| GPU (OpenGL) | Working | `panthor` — **Mali-G615 MC6 (Panfrost)**, `542–1400 MHz`, `10 ms` devfreq polling |
| GPU (Vulkan) | Working | `vulkan-panfrost` (`panvk`, Mesa `26.3.3`) — **Vulkan `1.4.363`** with `PAN_I_WANT_A_BROKEN_VULKAN_DRIVER=1` |
| Touchscreen & Stylus | Working | `novatek-nvt-spi` (`Novatek NT36532 Touchscreen` + `Novatek NT36532 Stylus`) |
| Pogo Keyboard | Working | `Pogo Keyboard Mode Switch` + auto-hiding `plasma-keyboard 6.8.4` (`TabletMode=auto`) |
| Wi-Fi | Working | `mt7921soc` (`2.4 GHz` + `5 GHz`) with calibration extracted from `nvdata` |
| Bluetooth | Working | `btmtkbeif` + `bluez`/`bluez-utils`/`bluedevil` (`hci0`) |
| Speakers & Mic | Working | `TB375FC` quad `aw88395` amps (calibrated from `persist`, `Amp0–3 = 600/720`) + ALSA UCM2 + PipeWire |
| Charging & USB-C Dock | Working | `mt6375-charger` / `upm6720` (`buntos-charge`) + `buntos-usb-host-watch` |
| Desktop & Stores | Working | KDE Plasma `6.8.4` (`kwin_wayland`), `cachyos-pi` (preinstalled app store, built natively for `aarch64`), `paru v2.2.1`, Flathub, `gamescope 3.17.4`, `gamemode 1.8.2` |

## Repository Layout

- `FINDINGS.md` — Every hardware quirk, root cause, and fix discovered during bring-up.
- `HANDOFF.md` — Verified live state on the tablet and next steps.
- `common/` — Shared configs across ARM64 tablets/handhelds:
  - `etc/polkit-1/rules.d/50-cachyos-pi.rules` — Passwordless Polkit for `cachyos-pi` (update username for your user)
  - `etc/sysctl.d/99-cachyos-tablet.conf` — CachyOS-inspired VM/network tuning adapted for 12 GiB RAM (no zram module)
  - `etc/systemd/system/seatd.service.d/vtbound.conf` — `seatd` `/run` write path fix
  - `etc/udev/rules.d/60-cachyos-ioschedulers.rules` — `kyber` I/O scheduler on UFS flash
  - `home/.config/kdeglobals` — BreezeDark + fast animation defaults
  - `usr/local/bin/start-tablet-plasma` — Clean KWin Wayland session launcher (`XDG_MENU_PREFIX=plasma-`, `org_kde_powerdevil`)
- `devices/` — Per-device bring-up overlays (see [`devices/README.md`](devices/README.md)):
  - `devices/lenovo-tb373fu/scripts/extract-firmware.sh` — Extracts required calibration & firmware read-only from `nvdata` and `vendor_a` inside `super`
- `pkgbuilds/` — `[arm-arch]` `aarch64` pacman repo builder (`build-repo.sh`, `exclude.txt`, `patches/`) that ports `CachyOS/CachyOS-PKGBUILDS` with an exclude-list approach (see [`pkgbuilds/README.md`](pkgbuilds/README.md)).
  - `devices/lenovo-tb373fu/configs/` — Sanitized live system & KDE configs copied from the working tablet:
    - `etc/systemd/system/` — `buntos-*` hardware services (explicitly **without** `buntos-slot-keep`), `gpu-tune.service`, `buntos-sound.service.d/volume.conf`
    - `etc/modprobe.d/90-buntos-tb375fc-gpu.conf` — `soft_max_mhz=1400`
    - `etc/modules-load.d/usb-host.conf` — `xhci-mtk-hcd`, `xhci-plat-hcd`, `usbhid`, `hid-generic`
    - `etc/environment` — PanVK v11 enable + 2 GiB single-file Mesa shader cache
    - `etc/fstab` — `btrfs` `noatime,compress=zstd:1,subvol=buntos-full`
    - `usr/local/sbin/` — `boot-android`, `buntos-firstboot`, `gpu-tune`, `speakers-unmute`
    - `home/.config/` — `kwinrc`, `kwinoutputconfig.json`
    - `home/Desktop/Reboot-to-Android.desktop` — One-tap switcher back to Android (`slot _a`)

## Dual-Boot Partition Layout (`/dev/sdc`, 4096-byte sectors)

- `sdc80` (`userdata`, Android `slot _a`): **`80.00 GiB`**
- `sdc83` (`PARTLABEL=buntos`, Arch ARM `slot _b`): **`147.38 GiB`** `btrfs` (default subvolume `buntos-full`)
- `boot_b`: DTB-embedded GKI v4 image with `buntos-recovery` (`vbmeta_b` byte `123` → `3` for AVB disabled on `slot _b` only; `vbmeta_a`, `lk_a`, `lk_b`, `super`, `nvram`, `nvdata`, `persist` untouched).

## Key Steps to Reproduce

1. **Build kernel + modules + `buntos-recovery` on ARM64:**
   ```bash
   git clone --depth=1 https://github.com/blackmallangcow/buntos-TB375FC.git
   cd buntos-TB375FC
   RUSTFLAGS='-C target-feature=+crt-static' CARGO_PROFILE_RELEASE_DEBUG=false \
     CARGO_PROFILE_RELEASE_STRIP=symbols \
     cargo build --release --locked -p buntos-recovery --target aarch64-unknown-linux-gnu
   JOBS=6 ./kernel/tb375fc/build.sh all
   ```
2. **Install modules & run `depmod`:**
   ```bash
   cp -a ~/buntos-build/tb375fc/modules/lib/modules/7.2.12-tb375fc-1 /usr/lib/modules/
   depmod -a 7.2.12-tb375fc-1
   ```
3. **Extract firmware from your own tablet partitions:**
   ```bash
   sudo ./devices/lenovo-tb373fu/scripts/extract-firmware.sh
   ```
4. **Build `initramfs` & `boot-menu.img`** (with `keep-slot` disabled in `initramfs/init`, `buntos.autoreboot=30` removed, and `drm_client_lib.active=` changed to `xrm_client_lib.active=` in `dev.cmdline`).
5. **Copy configs from `common/` and `devices/lenovo-tb373fu/configs/`**, enable `seatd`, `NetworkManager`, `buntos-gpu`, `buntos-display`, `buntos-wifi`, `buntos-bluetooth`, `bluetooth`, `buntos-sound`, `buntos-charge`, `buntos-usb-host-watch`, `gpu-tune`, and `fstrim.timer`.
6. **Install desktop & gaming stack** (`cachyos-pi` is the preinstalled store, not Discover):
   ```bash
   pacman -S plasma-desktop plasma-workspace kwin plasma-keyboard plasma-pa plasma-nm \
     bluedevil bluez bluez-utils powerdevil upower alsa-utils pipewire-pulse wireplumber \
     kscreen brightnessctl flatpak gamescope gamemode vulkan-panfrost vulkan-tools mesa-utils \
     firefox konsole dolphin spectacle okular ark gwenview
   ```
7. **Install `paru` and build `CachyOS/packageinstaller` (`cachyos-pi`)** — see `FINDINGS.md` for the 1-line GCC 16 `src/graphics.cpp` patch.

## Next Steps / Ideas

- Build **FEX-Emu** or **Box64** natively for running `x86_64` Steam on ARM64 Linux.
- Test USB-C DisplayPort output (`card1-DP-1`) and VA-API VP9 decoder (`bsp/lenovo-tb375fc/vaapi/`).
- Optional: enable `CONFIG_ZRAM` and `CONFIG_NET_SCH_CAKE` in `kernel/tb375fc/config/tb375fc.config` on next kernel rebuild.

## Credits

Driven and designed by **JoJo (GeorgieDoes)** (`JoJoStax`). Assisted by Gemini (used as a glorified search engine).
