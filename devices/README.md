# Device Overlays

Each supported ARM device lives in its own directory under `devices/<vendor>-<model>/`:

```text
devices/<vendor>-<model>/
  scripts/        # Read-only firmware extraction & helper scripts (no proprietary blobs)
  configs/        # Files mirroring / (etc/, usr/, home/) specific to this device
    etc/
    usr/
    home/
```

Shared desktop, sysctl, udev, and Polkit tuning lives in [`../common/`](../common/).

## Rules for Contributors

1. **Never commit secrets or proprietary blobs** (Wi-Fi credentials, MAC addresses, `nvram`/`nvdata`/`persist` dumps, or extracted firmware).
2. **Preserve bootloader safety** (e.g., never add `buntos-slot-keep` or scripts that modify `lk_a`/`lk_b`/`vbmeta_a`/`super`/`nvram`/`nvdata`/`persist`).
3. **Reference device:** [`lenovo-tb373fu/`](lenovo-tb373fu/) — Lenovo Idea Tab Pro (`TB373FU`, `mt6897` / Dimensity 8300).
