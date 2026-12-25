#!/bin/sh
# Runs in the nx build directory after linking; writes darkonss.nro two levels up.
# $1: the nx source directory (for the icon and romfs)
# $2: app version
# $3: directory with the HOME Menu shortcut payload (hbl.nso, hbl.npdm, default.nacp)

set -o xtrace
set -e

SOURCE_DIR="$1"
APP_TITLE="Darkon SS"
APP_AUTHOR="Based on YabaSanshiro NX by Thorhax"
APP_VERSION="$2"
FORWARDER_DIR="$3"

# romfs: the launcher's assets plus the shortcut payload and the icon shortcuts start from
rm -rf romfs
cp -r "${SOURCE_DIR}/launcher/romfs" romfs
mkdir -p romfs/fwd
cp "${FORWARDER_DIR}/hbl.nso" "${FORWARDER_DIR}/hbl.npdm" "${FORWARDER_DIR}/default.nacp" romfs/fwd/
cp "${SOURCE_DIR}/icon.jpg" romfs/fwd/icon.jpg

mv -f yabasanshiro darkonss.elf
nacptool --create "${APP_TITLE}" "${APP_AUTHOR}" "${APP_VERSION}" darkonss.nacp
elf2nro darkonss.elf ../../darkonss.nro --nacp=darkonss.nacp \
  --icon="${SOURCE_DIR}/icon.jpg" --romfsdir=romfs
