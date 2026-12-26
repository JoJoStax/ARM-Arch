# Findings & Fixes (`TB373FU` Arch Linux ARM)

Concise engineering log of every problem hit and how it was solved.

## Bootloader & Boot Image
- **Stock LK constraints:** No `fastboot boot`, rejects unsigned `dtbo`, asserts without AVB disabled (`vbmeta_b` byte `123` → `3` fixes `slot _b` while leaving `vbmeta_a` untouched). Use DTB-embedded `boot.img` (`test-kernel/build-test.sh`) alongside stock `vendor_boot_b`, `dtbo_b`, and `init_boot_b`.
- **Do not patch `lk_a`/`lk_b` for Orange State:** High brick risk on MediaTek. Once `mediatek-drm` binds `card1-DSI-1`, Linux owns the real display pipeline directly.
- **`buntos.autoreboot=30`:** Must be removed from `profiles/dev.cmdline` or the kernel cleanly reboots after ~30–42 seconds in initramfs.
- **`drm_client_lib.active=`:** Disables `fbcon` output on `simpledrm`. Replace with `xrm_client_lib.active=` (same length) for visible boot console.
- **Preserve A/B fallback:** Never install `buntos-slot-keep.service` and replace `recovery-action keep-slot` in `initramfs/init` with a no-op so LK falls back to Android (`slot _a`) after failed boots.
- **`buntos.lk_bootmode=8` (`bootreason=usb`):** Off-mode USB charging boot does **not** load `connsys` firmware in LK, so both `wlan0` (`mt7921soc`) and `hci0` (`btmtkbeif`) disappear for that boot. Reboot normally (`bootmode=0`) and both come right back.

## Display, Input, & Firmware
- **Missing `/lib/modules/7.2.12-tb375fc-1`:** Arch Linux ARM ships `7.1.6-1-aarch64-ARCH`; the tablet's kernel modules (`novatek-nvt-spi`, `panel-novatek-nt36532`, `mediatek-drm`, `panthor`, `mt7921soc`, `btmtkbeif`, `aw88395`, `fuse`, etc.) must be built from `buntos-TB375FC` and installed with `depmod -a 7.2.12-tb375fc-1`.
- **`display-up` dependency order:** `panel-novatek-nt36532` and `novatek-nvt-spi` (touch/stylus) depend on `mtk_smi`, `mtk_iommu`, and `tps65132_regulator` (LCD bias regulator at `i2c@11cc3000/regulator@3e`). Prepending `modprobe -a mtk_smi mtk_iommu tps65132_regulator spi-mt65xx novatek-nvt-spi` to `/usr/libexec/buntos/display-up` brings up `card1-DSI-1`, touchscreen (`event4`), and stylus (`event5`) reliably.
- **Proprietary firmware (`vendor_a` is `erofs`):** Extract `wifi-nvram.bin`, `WIFI_CUSTOM`, `BT_Addr` read-only from `nvdata`, and `novatek_ts_fw_boe.bin`, `novatek_ts_fw_tm.bin`, `aw883xx_acf_*.bin`, `BT_FW.cfg`, `soc7_0_ram_*` from `vendor_a` inside `super` using `dmsetup` (read-only) + `fsck.erofs`.
- **`seatd.service` fails with `Read-only file system`:** `ProtectSystem=strict` blocks binding `/run/seatd.sock` unless `ReadWritePaths=/run` is added in `/etc/systemd/system/seatd.service.d/vtbound.conf`.

## KDE Plasma 6.8.4
- **`plasmashell` segfaults on `labwc`:** Crashes in `KConfigGroup::config()` inside `Plasma::Corona::loadLayout()`. Run natively under **`kwin_wayland --drm --no-lockscreen --exit-with-session=plasmashell`** via `logind` on `tty1` (launching over SSH fails `logind` DRM master takeover).
- **Bottom panel cut off:** `kwinoutputconfig.json` had `"scale": 2.3` **times** `QT_SCALE_FACTOR=1.5` = `3.45×`. Fix: remove `QT_SCALE_FACTOR` and set native integer Wayland `"scale": 2` (`1472×920` logical on `2944×1840`).
- **Empty "All Applications" menu:** Because `kwin_wayland` is launched directly instead of `startplasma-wayland`, `XDG_MENU_PREFIX` was unset. Export `XDG_CURRENT_DESKTOP=KDE` and `XDG_MENU_PREFIX=plasma-` in `start-tablet-plasma` and run `XDG_MENU_PREFIX=plasma- kbuildsycoca6 --noincremental`.
- **Laggy effects:** Disable multi-pass `blurEnabled=false` and `contrastEnabled=false` over `2944×1840` and set `AnimationDurationFactor=0.5`.
- **Auto on-screen keyboard:** Install `plasma-keyboard 6.8.4-1` and set `[Input] TabletMode=auto` + `[Wayland] InputMethod=/usr/share/applications/org.kde.plasma.keyboard.desktop` + `VirtualKeyboardEnabled=true` in `kwinrc`.
- **Battery applet missing at login:** `upower` works out of the box (`battery_mm8013`), and `org_kde_powerdevil` must run inside the `dbus-run-session` alongside `kwin_wayland`. However, launching it simultaneously with `kwin_wayland` causes it to exit immediately because `QT_QPA_PLATFORM=wayland` is set before `$XDG_RUNTIME_DIR/wayland-0` exists (silently hidden by `>/dev/null 2>&1`). Fix: wait for `$XDG_RUNTIME_DIR/wayland-0` in `start-tablet-plasma`, export `WAYLAND_DISPLAY=wayland-0`, and log stderr to `/tmp/powerdevil.log`.
- **Brightness & Display/Resolution controls:** `/sys/class/backlight/backlight` (`0–100`) and PowerDevil's `BrightnessControl` DBus interface work out of the box once `org_kde_powerdevil` is running (and `org.kde.plasma.brightness` is enabled in the system tray). Install `kscreen` (`6.8.4-1`) for the KDE System Settings Display & Monitor module (resolution, scaling, and `30/60/120/144 Hz` refresh rate on `DSI-1`), plus `brightnessctl` for CLI backlight control.

## Audio (Quad `aw88395` Speakers + Mic)
- `buntos-bluetooth` failed until `bluez-utils` (`btmgmt`) was installed; `buntos-sound` failed until `alsa-utils` (`amixer`) was installed.
- Speakers produced no sound without `buntos`'s ALSA UCM2 profile (`/usr/share/alsa/ucm2/conf.d/TB375FC/`) and WirePlumber config (`/usr/share/wireplumber/wireplumber.conf.d/50-buntos-tb375fc-volume.conf`).
- **`pipewire-pulse` defunct bug:** Launching `pipewire`, `wireplumber`, and `pipewire-pulse` inside `start-tablet-plasma` collided with `systemd --user`'s enabled `pipewire.socket`/`pipewire-pulse.socket` (`Address already in use`). Let `systemd --user` manage PipeWire exclusively.
- Default `Amp0–3 PCM Playback Volume` is `144/720` (`20%`); `/usr/local/sbin/speakers-unmute` raises them to `600/720` (`83%`).

## GPU (`panthor` Mali-G615 MC6)
- `90-buntos-tb375fc-gpu.conf` defaults to `soft_max_mhz=542` (coil-whine guard). Raised to `1400`.
- `gpu-tune.service` raises `min_freq` from `265 MHz` → `542 MHz` and lowers `polling_interval` from `50 ms` → `10 ms` for instant boost ramp.
- Native **Vulkan `1.4.363`** requires `vulkan-panfrost` (`panvk`) **plus** `PAN_I_WANT_A_BROKEN_VULKAN_DRIVER=1` in `/etc/environment` (Valhall v11 gate in Mesa 26.3.3).

## Repositories & Apps
- **CachyOS:** No official `aarch64` pacman repo exists. Ported safe sysctl (`99-cachyos-tablet.conf`), `kyber` UFS I/O scheduler, `noatime,compress=zstd:1`, `fstrim.timer`, and `makepkg.conf` (`-j8`, `-march=native -O3`, `!debug`).
- **Steam Frame (`deckard`):** Only `core` and `extra` are publicly available at `https://steamdeck-packages.steamos.cloud/archlinux-deckard/archlinux/main/{core,extra}/os/aarch64/` (`HTTP 200`, XZ-compressed DBs). `core` ships `glibc 2.44` (vs Arch ARM `2.43`) and `extra` ships older `mesa 26.2.3` (vs Arch ARM `26.3.3`) and `gamescope 3.16.31-1` (vs Arch ARM `3.17.4-1`), plus `gamemode 1.8.2-3`. **No `steam`, `proton`, `fex`, or `box64` package** is published in those public repos (and `deckard`/`steamos-deckard`/`multilib` paths return `404`). Use native `Box64` (or `FEX-Emu`) for `x86_64` Steam on Arch ARM.
- **`CachyOS/packageinstaller` (`cachyos-pi`):** Compiles cleanly on ARM64 Qt 6.12 / GCC 16 after changing `hasVulkanGpu()` in `src/graphics.cpp` to `return false;` (avoids `VkPhysicalDevice` vs `void*` lambda concept error with `std::ranges::any_of` and uses reliable Panfrost OpenGL). Passwordless Polkit granted via `/etc/polkit-1/rules.d/50-cachyos-pi.rules`.
- **`paru v2.2.1`:** Compiles and installs cleanly via `makepkg -si`.
- **`Box64 v0.4.5` (`1ae1ea7`):** Builds natively on ARM64 with GCC `16.1.1`, CMake `4.5.2`, and Ninja (`-DARM64=ON -DARM_DYNAREC=ON -DCMAKE_BUILD_TYPE=Release`, `BOX32` enabled by default, `-j4` to stay within RAM). Installs `/usr/local/bin/box64`, `/etc/binfmt.d/box64.conf`, and `/etc/binfmt.d/box32.conf`.
  - **Kernel blocker & fix (updated after bootloop recovery):** The stock `7.2.12-tb375fc-1` build had `# CONFIG_BINFMT_MISC is not set`, so `systemd-binfmt` stayed inactive and `steam.sh` child x86 binaries failed with `Exec format error`. Commit `a30e776` rebuilt `out/arch/arm64/boot/Image` with `devices/lenovo-tb373fu/kernel-extras.config` (`CONFIG_BINFMT_MISC=y`, `CONFIG_ZRAM=m` with `lz4`/`zstd`, `CONFIG_NET_SCH_CAKE=m`) and **manually repacked `boot_b`** without re-running `kernel/tb375fc/test-kernel/build-test.sh` (`test.dtb` and `initramfs.cpio.lz4` remained from the earlier build).
  - **Bootloop root cause & recovery (2026-12-26):** That manually repacked `boot_b` caused LK to reject/reboot `slot _b` before the kernel started (`pstore` was empty). LK then fell back to Android (`slot _a`), which gets stuck on the Lenovo logo until its shrunk `80 GiB` `userdata` is formatted once. Restoring the verified PC backup `boot-menu.img` (`10b1373c...`) via `fastboot flash boot_b boot-menu.img && fastboot set_active b && fastboot reboot` recovered Arch Linux ARM completely with zero data loss (11/11 services `active`).
  - **Second attempt & safe module workaround (2026-12-26):** Even after `build-test.sh` finished cleanly (`test-kernel/images/boot.img`, `a57ce98f...`, `46017024` bytes, `3` FDTs, `buntos-recovery`, `xrm_client_lib.active=`, zero `buntos.autoreboot`), flashing it still fell back to Android with empty `pstore`. **Big discovery:** because `zram.ko` and `sch_cake.ko` share the exact `vermagic` (`7.2.12-tb375fc-1 SMP preempt mod_unload aarch64`), **both load directly on the working `boot-menu.img` kernel with zero `boot_b` changes!**
  - **Live `zram` + `sch_cake` setup (active):**
    - `/etc/modules-load.d/zram-cake.conf` loads `zram` and `sch_cake` at boot.
    - `common/etc/systemd/system/zram-swap.service` enables **`6 GiB zstd` zram swap** (`prio 100`).
    - `common/etc/sysctl.d/99-cachyos-tablet.conf` sets `vm.swappiness = 150`.
  - **Zero-risk path for `binfmt_misc`:** On Linux `7.2.12`, building `CONFIG_BINFMT_MISC=m` (`binfmt_misc.ko`) fails to insert on the stock `boot-menu.img` kernel with `Unknown symbol init_binfmt_misc (err -2)` because that symbol is only compiled into `vmlinux` when `CONFIG_BINFMT_MISC` is enabled. Never flash `test-kernel/images/{vendor_boot,dtbo,init_boot}.img` — keep stock `vendor_boot_b`, `dtbo_b`, and `init_boot_b`.
  - **Steam via `Box64`/`BOX32` without `binfmt_misc` (tested 2026-12-26):**
    - Running `box64 ~/.local/share/Steam/ubuntu12_32/steam` directly with `LD_LIBRARY_PATH` and `BOX64_LD_LIBRARY_PATH` pointing into `ubuntu12_32/steam-runtime/` worked immediately without `binfmt_misc`: downloaded and installed both the **`424 MB` Steam client update** and the **`504 MB` `steamrt64` runtime** cleanly.
    - Remaining blocker under `Box32`: `dlmopen("steamui.so")` fails because 8 `i386` libraries are missing from Arch ARM and Steam's scout runtime (`libXtst.so.6`, `libgobject-2.0.so.0`, `libglib-2.0.so.0`, `libgio-2.0.so.0`, `libgtk-x11-2.0.so.0`, `libpipewire-0.3.so.0`, `libpulse.so.0`, `libgdk_pixbuf-2.0.so.0`).
    - **FEX-Emu + Ubuntu 24.04 RootFS breakthrough (WORKING 2026-12-26):**
      - Built `FEX-Emu` natively on `TB373FU` with `clang` + `lld` + `Ninja` + `-DCMAKE_CXX_SCAN_FOR_MODULES=OFF` and `FMT_MODULE=OFF` (works around CMake 4.5 / GCC 16 `std.cc` module bug).
      - Extracted official **Ubuntu 24.04 (`noble`)** RootFS via `FEXRootFSFetcher -y -x --distro-name=ubuntu --distro-version=24.04 --distro-list-first` (zero FUSE overhead on `btrfs`).
      - Enabled **`--xwayland`** on `kwin_wayland` in `start-tablet-plasma` (`xorg-xwayland 26.1.0-1`).
      - Installed 7 matching **Ubuntu 24.04 (`noble`, `glibc 2.39`) `i386` libraries** into `Ubuntu_24_04/usr/lib/i386-linux-gnu/`: `libuuid1`, `libasound2t64`, `libsm6`, `libice6`, `libxcb-res0`, `libpipewire-0.3-0t64`, `libxtst6` *(do NOT mix Debian sid `.debs` — triggers `GLIBC_ABI_GNU_TLS`/`GLIBC_2.43` errors)*, plus `libgtk2.0-0t64:i386`.
      - Launched cleanly via `/usr/local/bin/steam-fex -noverifyfiles -cef-disable-gpu` (`STEAM_RUNTIME=0`, `LD_LIBRARY_PATH=$STEAM_ROOT/ubuntu12_32` so Ubuntu 24.04's `libxcb` is not shadowed). Verified `steam`, `FEXServer`, `pressure-vessel-wrap`, `srt-logger`, `steamwebhelper`, and `CCompatManager` running live with **zero `binfmt_misc` and zero `boot_b` changes**.
