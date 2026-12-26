# ARM-Arch Roadmap

## Phase 1 — Reference Device (`TB373FU`) Polish *(mostly done)*
- [x] Mainline `7.2.12-tb375fc-1` kernel + bare-metal Arch Linux ARM dual-boot (`slot _b`) alongside Android (`slot _a`)
- [x] Display (`2944×1840`), touchscreen, stylus, Mali-G615 GPU (OpenGL + Vulkan `1.4.363`), Wi-Fi, Bluetooth, quad speakers, charging, USB-C dock/host
- [x] KDE Plasma `6.8.4` + `plasma-keyboard` + `cachyos-pi` + `paru` + `gamescope` + `gamemode`
- [x] `zram` (`6 GiB zstd`) + `sch_cake` loaded cleanly as modules
- [ ] Build `CONFIG_BINFMT_MISC=m` (`binfmt_misc.ko`) to enable `Box64` / `BOX32` / Steam without reflashing `boot_b`
- [ ] Test USB-C DisplayPort output (`card1-DP-1`) and VA-API VP9 hardware decode

## Phase 2 — x86_64 Compatibility & Valve Stack
- [x] Native `Box64 v0.4.5` (`BOX32`) + Steam client (`424 MB`) and `steamrt64` (`504 MB`) downloaded without `binfmt_misc`
- [ ] Lightweight **`FEX-Emu`** + Ubuntu `x86`/`x86_64` RootFS (`FEXInterpreter` directly — zero `boot_b` changes required!) with **host thunk libraries** enabled so x86/x86_64 apps hit bare-metal **Mali-G615 Panfrost/PanVK** and **PipeWire** directly
- [ ] Lightweight **`paru`/`AUR` helper for x86_64-only packages** running through FEX (extracting prebuilt x86_64 binaries/AppImages directly into `~/.local/opt/` without heavy containers)
- [ ] Safe opt-in integration with Valve's Steam Frame (`deckard`) packages where compatible with Arch Linux ARM

## Phase 3 — Future Web Installer & Bootable Image
Goal: make installing **ARM-Arch** effortless for newcomers without manual bring-up steps.

- **Preferred for Android/LK tablets — Browser Web Installer (WebUSB / WebFastboot, GrapheneOS-style):**
  - Runs straight from Chromium/Edge/Brave with zero PC software install
  - Detects connected device model, verifies SHA-256 checksums, flashes `boot_b` + `btrfs` rootfs image, and preserves Android `slot _a` + LK A/B fallback (never silently installs `buntos-slot-keep`)
  - **No proprietary blobs bundled** — runs each device's `extract-firmware.sh` read-only from the user's own partitions on first boot
- **For UEFI `aarch64` devices (laptops, SBCs, VMs):**
  - Bootable UEFI `aarch64` live/installer ISO (`mkosi` or `archiso`)
- **Shared installer features:**
  - Pre-configured KDE Plasma `6.8` + `plasma-keyboard` + `cachyos-pi` + `paru` + CachyOS-inspired tuning (`zram`, `sysctl`, `kyber`, `fstrim.timer`)
  - Device overlay selector (`devices/<vendor>-<model>/`) applying only that device's systemd units, udev rules, display scaling, and firmware extraction script

## Phase 4 — Safe System & Kernel Upgrades + `deckard` Package Porting
- **Normal `pacman -Syu` + KDE reboot notifications:** Keep `IgnorePkg = linux-aarch64 linux-firmware linux-firmware-*`, snapshot `/` read-only (`btrfs subvolume snapshot -r / /.snapshots/$(date +%F)`) before big upgrades, and let KDE notify when a reboot is needed.
- **Safe kernel upgrades (`linux-tb373fu` PKGBUILD):**
  - Bundle `/usr/lib/modules/<ver>` and a pre-verified `boot-<ver>.img` together so `Image`, `initramfs` (`btrfs.ko`), and `test.dtb` can never drift out of sync.
  - Always save the working `boot_b` as `/boot/arm-arch/boot.prev.img` before flashing a new image.
  - Keep `buntos-recovery` and LK's A/B fallback intact (never `buntos-slot-keep`).
  - Explore enabling `CONFIG_KEXEC=y` so candidate kernels can be test-booted directly in RAM before touching `boot_b` (hard reboot immediately returns to the proven `boot_b`).
- **Selective Valve Steam Frame (`deckard`) package porting:**
  - Do **not** blindly overlay Valve's `core`/`extra` on Arch Linux ARM (avoids `glibc 2.44` vs `2.43` mismatches and downgrading `mesa 26.3.3` → `26.2.3`).
  - Audit each `deckard` package individually, **blacklist Snapdragon/hardware-specific packages** (e.g., `linux-*-deckard`, Qualcomm firmware, vendor-specific blobs), and rebuild/port useful hardware-agnostic packages cleanly for **any `aarch64` device** in `[arm-arch]`.

