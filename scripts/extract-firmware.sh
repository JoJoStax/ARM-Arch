#!/bin/bash
# Extract TB373FU firmware & calibration read-only from your own tablet partitions.
# Requires: dmsetup, erofs-utils (fsck.erofs), python3.
set -euo pipefail

DEST=/lib/firmware/lenovo/tb375fc
mkdir -p "$DEST" /mnt/nvdata_ro /tmp/vendor_fw

# 1. Wi-Fi & BT calibration from nvdata (read-only)
mount -o ro /dev/disk/by-partlabel/nvdata /mnt/nvdata_ro
cp /mnt/nvdata_ro/APCFG/APRDEB/WIFI "$DEST/wifi-nvram.bin"
[ -f /mnt/nvdata_ro/APCFG/APRDEB/WIFI_CUSTOM ] && cp /mnt/nvdata_ro/APCFG/APRDEB/WIFI_CUSTOM "$DEST/WIFI_CUSTOM"
[ -f /mnt/nvdata_ro/APCFG/APRDEB/BT_Addr ] && cp /mnt/nvdata_ro/APCFG/APRDEB/BT_Addr "$DEST/BT_Addr"
umount /mnt/nvdata_ro

# 2. Locate vendor_a linear extent inside Android super partition (LP v10.2)
SUPER=/dev/disk/by-partlabel/super
read -r START LEN < <(python3 - "$SUPER" <<'PY'
import struct, sys
with open(sys.argv[1], "rb") as f:
    f.seek(0x3000)
    hdr = f.read(128)
    hsz = struct.unpack("<I", hdr[8:12])[0]
    tables_sz = struct.unpack("<I", hdr[44:48])[0]
    p_off, p_num, p_esz = struct.unpack("<III", hdr[80:92])
    e_off, e_num, e_esz = struct.unpack("<III", hdr[92:104])
    f.seek(0x3000 + hsz)
    tables = f.read(tables_sz)
    extents = [struct.unpack("<QIQI", tables[e_off+i*e_esz:e_off+i*e_esz+24]) for i in range(e_num)]
    for i in range(p_num):
        p = tables[p_off+i*p_esz:p_off+i*p_esz+52]
        name = p[:36].split(b"\x00")[0].decode()
        if name == "vendor_a":
            first_ext = struct.unpack("<I", p[40:44])[0]
            num_sec, _, target_data, _ = extents[first_ext]
            print(target_data, num_sec)
            break
PY
)

dmsetup create vendor_ro --readonly --table "0 ${LEN} linear ${SUPER} ${START}"
fsck.erofs --extract=/tmp/vendor_fw --path=firmware /dev/mapper/vendor_ro
dmsetup remove vendor_ro

for f in novatek_ts_fw_boe.bin novatek_ts_fw_tm.bin aw883xx_acf_gyt.bin aw883xx_acf_yc.bin BT_FW.cfg; do
  [ -f "/tmp/vendor_fw/$f" ] && cp "/tmp/vendor_fw/$f" "$DEST/$f"
done
cp /tmp/vendor_fw/*soc7_0* "$DEST/" 2>/dev/null || true
rm -rf /tmp/vendor_fw

echo "Installed firmware to $DEST:"
ls -lh "$DEST"
