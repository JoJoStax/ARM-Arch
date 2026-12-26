# ARM-Arch Roadmap

## Phase 1 — Reference Device (`TB373FU`) Polish *(mostly done)*
- [x] Mainline `7.2.12-tb375fc-1` kernel + bare-metal Arch Linux ARM dual-boot (`slot _b`) alongside Android (`slot _a`)
- [x] Display (`2944×1840`), touchscreen, stylus, Mali-G615 GPU (OpenGL + Vulkan `1.4.363`), Wi-Fi, Bluetooth, quad speakers, charging, USB-C dock/host
- [x] KDE Plasma `6.8.4` + `plasma-keyboard` + `cachyos-pi` + `paru` + `gamescope` + `gamemode`
- [x] `zram` (`6 GiB zstd`) + `sch_cake` loaded cleanly as modules
- [ ] Build `CONFIG_BINFMT_MISC=m` (`binfmt_misc.ko`) to enable `Box64` / `BOX32` / Steam without reflashing `boot_b`
- [ ] Test USB-C DisplayPort output (`card1-DP-1`) and VA-API VP9 hardware decode

## Phase 2 — x86_64 Compatibility & Valve Stack
- [ ] Native `Box64` + `FEX-Emu` + `Proton` recipes for running x86_64 Linux/Windows games on `aarch64`
- [ ] Safe opt-in integration with Valve's Steam Frame (`deckard`) packages where compatible with Arch Linux ARM

## Phase 3 — Future Bootable ISO / Disk Image Installer
Goal: make installing **ARM-Arch** easy for newcomers without manual bring-up steps.

- **Two target formats:**
  1. **UEFI `aarch64` live/installer ISO** (for ARM laptops, SBCs, and VMs with UEFI/GRUB/systemd-boot).
  2. **Android-style fastboot / `btrfs` image bundle** (for locked/LK tablets like `TB373FU` that use `boot.img` + `PARTLABEL=buntos` + `buntos-recovery` instead of UEFI).
- **Planned installer features:**
  - Pre-configured KDE Plasma `6.8` + `plasma-keyboard` + `cachyos-pi` + `paru` + CachyOS-inspired tuning (`zram`, `sysctl`, `kyber`, `fstrim.timer`)
  - Device overlay selector (`devices/<vendor>-<model>/`) applying only that device's systemd units, udev rules, display scaling, and firmware-extraction script
  - **No proprietary blobs bundled** — runs each device's `extract-firmware.sh` read-only from the user's own partitions during install
  - Preserves dual-boot and vendor A/B fallback safety by default (never silently installs `buntos-slot-keep`)
- **Build tooling candidate:** `mkosi` or `archiso` (for UEFI `aarch64` ISOs) + `mkfs.btrfs --rootdir` image builder (for Android/LK tablets).
