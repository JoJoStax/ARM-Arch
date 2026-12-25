#!/usr/bin/env bash
set -euo pipefail

# Build an aarch64 pacman repository ([arm-arch]) from CachyOS-PKGBUILDS
# using an exclude-list approach: if it is not in exclude.txt, try to build it.
#
# Usage:
#   ./build-repo.sh                  # attempt all non-excluded PKGBUILDs
#   ./build-repo.sh pkg1 pkg2 ...    # build only the named directories

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORK_DIR="${WORK_DIR:-$SCRIPT_DIR/work}"
OUT_DIR="${OUT_DIR:-$SCRIPT_DIR/out/aarch64}"
REPO_NAME="${REPO_NAME:-arm-arch}"
EXCLUDE_FILE="$SCRIPT_DIR/exclude.txt"
PATCHES_DIR="$SCRIPT_DIR/patches"
UPSTREAM_REPO="${UPSTREAM_REPO:-https://github.com/CachyOS/CachyOS-PKGBUILDS.git}"
LOG_FILE="$WORK_DIR/build.log"

mkdir -p "$WORK_DIR/stage" "$OUT_DIR"
: > "$LOG_FILE"

if [ ! -d "$WORK_DIR/CachyOS-PKGBUILDS/.git" ]; then
    echo "Cloning $UPSTREAM_REPO..."
    git clone --depth=1 "$UPSTREAM_REPO" "$WORK_DIR/CachyOS-PKGBUILDS"
else
    echo "Updating CachyOS-PKGBUILDS..."
    git -C "$WORK_DIR/CachyOS-PKGBUILDS" pull --ff-only
fi

is_excluded() {
    local pkg="$1"
    [ -f "$EXCLUDE_FILE" ] || return 1
    while IFS= read -r line; do
        line="${line%%#*}"
        line="$(echo "$line" | xargs)"
        [ -z "$line" ] && continue
        if [ "$pkg" = "$line" ]; then
            return 0
        fi
        # Support trailing-hyphen prefix entries like "lib32-" or "linux-cachyos"
        if [[ "$line" == *- && "$pkg" == "$line"* ]]; then
            return 0
        fi
    done < "$EXCLUDE_FILE"
    return 1
}

targets=()
if [ "$#" -gt 0 ]; then
    targets=("$@")
else
    for d in "$WORK_DIR/CachyOS-PKGBUILDS"/*/; do
        [ -f "$d/PKGBUILD" ] || continue
        targets+=("$(basename "$d")")
    done
fi

built=0
skipped=0
failed=0

for pkg in "${targets[@]}"; do
    src="$WORK_DIR/CachyOS-PKGBUILDS/$pkg"
    if [ ! -f "$src/PKGBUILD" ]; then
        echo "[MISS] $pkg (no PKGBUILD)" | tee -a "$LOG_FILE"
        failed=$((failed + 1))
        continue
    fi
    if is_excluded "$pkg"; then
        echo "[SKIP] $pkg (excluded)" | tee -a "$LOG_FILE"
        skipped=$((skipped + 1))
        continue
    fi

    stage="$WORK_DIR/stage/$pkg"
    rm -rf "$stage"
    cp -a "$src" "$stage"

    # Allow aarch64 builds if PKGBUILD only declares x86_64
    if grep -q "^arch=" "$stage/PKGBUILD" && ! grep -qE "'(any|aarch64)'|\"(any|aarch64)\"" "$stage/PKGBUILD"; then
        sed -i "s/^arch=(\(.*\))/arch=(\1 'aarch64')/" "$stage/PKGBUILD"
    fi

    # Apply optional patches from pkgbuilds/patches/<pkg>/*.patch
    if [ -d "$PATCHES_DIR/$pkg" ]; then
        for p in "$PATCHES_DIR/$pkg"/*.patch; do
            [ -f "$p" ] || continue
            echo "[PATCH] $pkg: $(basename "$p")" | tee -a "$LOG_FILE"
            patch -d "$stage" -p1 < "$p"
        done
    fi

    echo "[BUILD] $pkg..."
    if (cd "$stage" && PKGDEST="$OUT_DIR" makepkg -s --noconfirm --needed >>"$LOG_FILE" 2>&1); then
        echo "[OK] $pkg" | tee -a "$LOG_FILE"
        built=$((built + 1))
    else
        echo "[FAIL] $pkg (see $LOG_FILE)" | tee -a "$LOG_FILE"
        failed=$((failed + 1))
    fi
done

if compgen -G "$OUT_DIR/*.pkg.tar.*" >/dev/null; then
    echo "Updating repo database $OUT_DIR/${REPO_NAME}.db.tar.gz..."
    repo-add "$OUT_DIR/${REPO_NAME}.db.tar.gz" "$OUT_DIR"/*.pkg.tar.*
fi

echo "Summary: built=$built skipped=$skipped failed=$failed"
echo "Log: $LOG_FILE"
