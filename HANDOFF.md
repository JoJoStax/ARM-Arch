# Antigravity Handoff — `TB373FU` (`ARM-Arch`)

Everything below is the verified live state on the tablet as of **2026-12-26**.

## Live System
- **Device:** Lenovo Idea Tab Pro (`TB373FU`, Dimensity 8300 / `mt6897`, 12 GiB RAM, UFS `sdc`)
- **OS:** Bare-metal **Arch Linux ARM (`aarch64`)** on **`slot _b`** (`sdc83`, `147.38 GiB` `btrfs`, subvol `buntos-full`, `noatime,compress=zstd:1`)
- **Dual-boot:** **Android (`slot _a`)** kept safe with **`80.00 GiB` `userdata`** (`sdc80`, will factory-reset once on first Android boot after shrink). Desktop shortcut `Reboot to Android` runs `sudo /usr/local/sbin/boot-android`.
- **Kernel:** `7.2.12-tb375fc-1` (`buntos-TB375FC` + `mt6897-lenovo-tb373fu.dtb`, `boot-menu.img` flashed to `boot_b` with static Rust `buntos-recovery` Volume-Down boot menu).
- **Boot safety:** `buntos-slot-keep` is **not** installed and `keep-slot` in `initramfs/init` is disabled — LK's automatic A/B fallback to Android on failure is preserved. **Do not flash `boot_b` without a proven image.**

## Verified Working Hardware
- **Display:** `mediatek-drm` `card1-DSI-1` (`2944×1840`, native integer `2×` Wayland scale) + `card1-DP-1`.
- **GPU:** `panthor` **Mali-G615 MC6** — OpenGL + **Vulkan `1.4.363`** (`panvk`, Mesa `26.3.3`, `PAN_I_WANT_A_BROKEN_VULKAN_DRIVER=1`). `gpu-tune.service` sets `min_freq=542 MHz`, `max_freq=1400 MHz`, `polling_interval=10 ms` (`simple_ondemand`). Optional gaming boost helper: `arm-arch-gpu-boost [max|auto|status]` (`userspace` pinned at `1400 MHz`).
- **Touch & Stylus:** `Novatek NT36532 Touchscreen` (`event4`) + `Novatek NT36532 Stylus` (`event5`, paused for investigation) + `Pogo Keyboard Mode Switch` (`event3`).
- **USB-C Dock / Host:** `tcpci_mt6375` + `buntos-usb-host-watch.service` + `/etc/modules-load.d/usb-host.conf` (`xhci-mtk-hcd`, `xhci-plat-hcd`, `usbhid`, `hid-generic`).
- **Wi-Fi / BT / Audio:** `mt7921soc`, `btmtkbeif`, quad `aw88395` speakers (`systemd --user` PipeWire/WirePlumber).
- **Desktop & Packages:** KDE Plasma `6.8.4` (`kwin_wayland`), `cachyos-pi` (preinstalled store), `paru v2.2.1`, custom pacman repo **`[arm-arch]`** (`https://jojostax.github.io/arm-arch-repo/$arch`).
- **Emulation & Tuning:** `Box64` (local/AUR-only, not in `[arm-arch]`), `FEX-Emu`, `zram` (`6 GiB zstd`, `vm.swappiness=150`), `sch_cake`, `cpu-perf-tune.service` (`performance` on `policy4`/`policy7`, `schedutil` on `policy0`, KSM off), `/etc/sysctl.d/99-cachyos-tablet.conf`, `kyber` on `sdc`.

## Native ARM64 Steam & Deadlock (Verified Rendering Cleanly)
- **Steam Client:** Valve official native **`steamrtarm64`** (`linuxarm64`, `buildid=1798075442`) installed at `/home/jojo/steam-arm64/` (`/usr/local/bin/steam -> /usr/local/bin/steam-arm64`).
- **Proton:** **`Proton 11.0 (ARM64)`** (`ARM64EC`, runs Deadlock far better than Experimental) + `SteamLinuxRuntime_4-arm64`.
- **DXVK Fork (`JoJoStax/panDXVK`):**
  - Fork of [`isygold/panDXVK`](https://github.com/isygold/panDXVK) at [`https://github.com/JoJoStax/panDXVK`](https://github.com/JoJoStax/panDXVK)
  - Fix commit: **`9d4b975`** (*preserve mutable UNORM/SRGB view families in `src/d3d11/d3d11_texture.cpp` and remap BC → ASTC 4×4 in `CheckViewCompatibility()` + `GetFormatSupportFlags()`*)
  - Perf commit: **`9436023`** (*persistent BC→ASTC worker thread pool + sharded FNV-1a ASTC 4×4 disk cache in `src/util/util_bc_to_astc.h`*)
  - CI builds (x64 + x32, `ASTC spec gate` green): [Run #52021503216](https://github.com/JoJoStax/panDXVK/actions/runs/52021503216) (`9d4b975`), [Run #52023326532](https://github.com/JoJoStax/panDXVK/actions/runs/52023326532) (`9436023`)
  - Installed globally at **`/usr/local/share/arm-arch/pandxvk/{x64,x32}/`** and into **`Proton 11.0 (ARM64)/files/lib/wine/dxvk/{x86_64,i386}-windows/`** (`*.orig` backups kept), plus `Deadlock/game/bin/win64/` (so `WINEDLLOVERRIDES="d3d11,dxgi,d3d10core,d3d9=n,b"` loads patched `x64` `panDXVK` instead of Proton's stock `aarch64-windows` DXVK).
- **Vulkan Implicit Layer (`common/vulkan/panvk-dxvk-shim/`):**
  - Commit **`f004074`**: Strictly **opt-in** via `ARMARCH_ENABLE_PANVK_SHIM=1` (NEVER enable globally — prevents `kwin_wayland` reboot recursion crash).
  - Commits **`12d70f0`**, **`9c26753`**: Advertises `fillModeNonSolid = VK_TRUE` (clamps non-solid `polygonMode` to `FILL`), remaps BC1–BC7 → ASTC 4×4 in `vkGetPhysicalDeviceFormatProperties[2][KHR]` and `vkGetPhysicalDeviceImageFormatProperties[2][KHR]`, and gates optional `textureCompressionBC` spoof behind `ARMARCH_FAKE_BC=1` (masked back to `VK_FALSE` in `vkCreateDevice`).
- **Deadlock (`1422450`) Verification:**
  - `Cannot create texture`: `3,548` → **`0`**
  - `Cannot create shader resource view`: `2,370` → **`0`**
  - `panDXVK gplasync=2`: first pipeline linked in **`0.058 ms`**
  - Launches cleanly with good graphics on Mali-G615 MC6 (`panvk 26.3.3`), currently CPU/GPU-bound (performance tuning phase).
- **Current `dxvk.conf` (`/usr/local/share/arm-arch/pandxvk/dxvk.conf` & `Deadlock/game/bin/win64/dxvk.conf`):**
  ```ini
  dxvk.gplAsyncMode = 2
  dxvk.numAsyncThreads = 4
  dxvk.numCompilerThreads = 4
  dxvk.tilerMode = True
  dxvk.enableStateCache = True
  dxvk.hud = fps
  ```

## Backups on Host PC (Do Not Delete)
- `/home/jojo/tablet-backup-HA2FLZ3X/` (user Downloads/PDFs incl. `No name.pdf`, plus `partitions/` calibration/stock/GPT backups)
- `/home/jojo/tablet-fw/buntos-slot-b/` (`boot-menu.img`, `boot-display.img`, `boot-rescue.img`, `vbmeta_b_disabled.img`)
- Never touch `nvram`, `nvdata`, `persist`, `protect1`, `protect2`, `lk_a`, `lk_b`, `vbmeta_a`, or `super`.

## Performance & Innovation Roadmap
1. **Persistent BC→ASTC worker thread pool** in `JoJoStax/panDXVK` (`src/util/util_bc_to_astc.h`): currently spawns/joins up to 8 `std::thread`s per texture upload (7–10 MB/s single-threaded on Mali).
2. **Content-addressed ASTC disk cache** in `JoJoStax/panDXVK`: cache transcoded ASTC 4×4 blocks on disk so subsequent launches skip CPU re-encoding.
3. **ARM-Arch `panDXVK` package** in `[arm-arch]` so other TB373FU/ARM Arch users get patched `panDXVK` + `dxvk.conf` + `arm-arch-gpu-boost` automatically.
4. **In-game & launch tuning:** test `sudo arm-arch-gpu-boost max`, `DXVK_LOG_LEVEL=none`, and lower render resolution (`-w 960 -h 540` or in-game FSR/render scale).
5. **Revisit stylus** (`event5` / `Lenovo Tab Pen Plus`) when ready.
