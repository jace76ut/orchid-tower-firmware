#!/bin/sh
# Stops a build that some towers couldn't install over Wi-Fi: check_size.sh <firmware.bin>
# Towers on the default partition scheme have 1,310,720 bytes (0x140000) for an update; a larger file fails there with
# "Not Enough space". Prints the size, and fails when the file is over the limit.
LIMIT=1310720
[ -s "$1" ] || { echo "::error::No firmware file at $1"; exit 1; }
SIZE=$(wc -c < "$1" | tr -d ' ')
if [ "$SIZE" -gt "$LIMIT" ]; then
  echo "::error::Firmware is $SIZE bytes, $((SIZE - LIMIT)) over the $LIMIT byte update space. Not published: make it smaller first."
  exit 1
fi
echo "Firmware is $SIZE bytes; $((LIMIT - SIZE)) bytes left of $LIMIT."
[ -z "$GITHUB_OUTPUT" ] || echo "bytes=$SIZE" >> "$GITHUB_OUTPUT"
