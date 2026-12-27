# `mesa-panvk-armarch` — Side-by-Side Mesa 27.0 PanVK (`panthor`) for Mali-G615

Experimental Linux `aarch64` glibc build of **Mesa `27.0.0-devel`** (`3d8cf514edb55209111fbda3dbc6d6cb48717af0`) with the MIT-licensed Mali-G615 (`Valhall v11`) patch series from [`zenithblue-oss/panvk-kbase-android`](https://github.com/zenithblue-oss/panvk-kbase-android) compiled against Linux mainline **`panthor`**.

## Why Side-by-Side?

- Installs strictly into `/opt/arm-arch-panvk/` plus `/usr/local/bin/arm-arch-panvk`.
- Never overwrites `/usr/lib/libvulkan_panfrost.so` or `/usr/share/vulkan/icd.d/panfrost_icd.json`, so **`kwin_wayland` and system boot stay 100% untouched**.

## Key Mali-G615 (`v11`) Breakthroughs Included

- **Driver-side GPU compute BC1–BC7 transcoding** (lowmem ETC2/EAC for BC1–BC5, ASTC 4×4 HDR for BC6H, AFRC 8bpp for BC1/BC7) — eliminates CPU BC→ASTC upload stalls and cuts compressed texture VRAM by 2–3×.
- **`gpu_prerast` compute emulation** for `fillModeNonSolid`, geometry shaders (with pass-through GS skip), tessellation, transform feedback, clip/cull distances, and 32 vertex inputs.
- **Direct3D 12 (`vkd3d-proton`) FL 12_0 / 12_1** support.
- **Unified-memory optimizations:** lazy-commit `gpu_prerast` + `tess` arenas (saves ~160 MiB per DXVK device), CSF workgroup memory reuse (`0054`, `0064`), and attachment-less draw-area scissor optimization (`0014`, `0015`).

## Build on TB373FU (`aarch64`)

```bash
cd ~/ARM-Arch/pkgbuilds/local/mesa-panvk-armarch
ARM_ARCH_JOBS=4 makepkg -si
```

> Note: Keep `ARM_ARCH_JOBS=4` (default) on 12 GiB RAM tablets so LLVM/Clang link steps do not trigger OOM.

## Quick Verification & A/B Testing

```bash
# Verify the side-by-side ICD enumerates Mali-G615 MC6 via panthor
arm-arch-panvk vulkaninfo --summary

# Test a game in Steam launch options (no panvk-dxvk-shim or panDXVK needed!)
arm-arch-panvk %command%
```

### Useful Driver Knobs
- `PANVK_BC_ALIAS=exact` — disable `keep` aliasing if a placed BC texture shows stale blocks
- `PANVK_BC_RAW=plane` — bit-exact BC4/BC5 cross-sign copies
- `PANVK_DEBUG=mem` — log driver memory accounting
- `PANVK_CSF_DRAW_AREA=0` — disable attachment-less scissor draw-area optimization if debugging a render glitch
