# `[arm-arch]` Pacman Repository Builder

This directory builds a custom **`aarch64` pacman repository (`[arm-arch]`)** so anyone running ARM-Arch can install CachyOS-ported tweaks, desktop apps, and ARM-Arch packages directly with `pacman`.

> **Design rule:** We use an **exclude list (`exclude.txt`)**, not an allowlist. If a package from `CachyOS/CachyOS-PKGBUILDS` is `arch=('any')` or builds cleanly on `aarch64`, it is included automatically.

## Layout

- `exclude.txt` — Packages known to be `x86_64`-only or hardware-incompatible (with reasons).
- `patches/<pkg>/` — Optional small patches applied before `makepkg` (e.g. GCC 16 or ARM64 fixes).
- `build-repo.sh` — Pulls `CachyOS/CachyOS-PKGBUILDS`, skips `exclude.txt`, patches `arch=()` to include `aarch64`, builds packages into `out/aarch64/`, and generates `arm-arch.db.tar.gz` with `repo-add`.

## Build the Repo (on an `aarch64` host)

```bash
# Build specific packages first:
./pkgbuilds/build-repo.sh cachyos-settings cachyos-ananicy-rules

# Or attempt all non-excluded packages from CachyOS-PKGBUILDS:
./pkgbuilds/build-repo.sh
```

Output lands in `pkgbuilds/out/aarch64/` (gitignored — host binaries via **GitHub Pages** or **GitHub Releases** in a separate repo such as `JoJoStax/arm-arch-repo` so `ARM-Arch` stays clean and lightweight).

## End-User `/etc/pacman.conf`

Once hosted (e.g. on GitHub Pages):

```ini
[arm-arch]
SigLevel = Optional TrustAll   # replace with GPG-signed repo key before stable release
Server = https://jojostax.github.io/arm-arch-repo/$arch
```

Put `[arm-arch]` **above** `[core]`/`[extra]` if you want ARM-Arch overrides to take precedence, or **below** if you only want extra packages.

## Local Testing

```ini
[arm-arch]
SigLevel = Optional TrustAll
Server = file:///home/jojo/ARM-Arch/pkgbuilds/out/$arch
```

Then run `sudo pacman -Sy`.
