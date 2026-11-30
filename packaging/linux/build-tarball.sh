#!/usr/bin/env bash
# Package a built trippy binary as a self-contained Linux tarball (any distro with a
# glibc new enough for the build host and the usual X11/Wayland/ALSA/Pulse libs).
#   packaging/linux/build-tarball.sh <version> <path/to/trippy> <output.tar.gz>
# The tarball unpacks to TRIPPY/ with run + install scripts; no SDL needed on the target
# when the binary was built with -DTRIPPY_VENDOR_SDL=ON.
set -euo pipefail
VERSION="$1"; BIN="$2"; OUT="$(realpath -m "$3")"
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$HERE/../.." && pwd)"
STAGE="$(mktemp -d)"; D="$STAGE/TRIPPY"
mkdir -p "$D/bin" "$D/share"
cp "$BIN" "$D/bin/trippy"; chmod +x "$D/bin/trippy"
mkdir -p "$D/share/trippy"
cp -R "$ROOT/assets" "$D/share/trippy/assets"
rm -rf "$D/share/trippy/assets/sprites/legacy"
cp "$HERE/trippy.desktop" "$HERE/io.github.noisyloop.trippy.metainfo.xml" "$D/share/"
cp "$HERE/trippy.png" "$D/share/trippy.png"
cp "$ROOT/LICENSE" "$D/"
cat > "$D/trippy" <<'RUN'
#!/bin/sh
# Run in place: bin/trippy finds ../share/trippy/assets by itself.
here="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
exec "$here/bin/trippy" "$@"
RUN
chmod +x "$D/trippy"
cat > "$D/install.sh" <<'INST'
#!/bin/sh
# Per-user install (no root):  ./install.sh   -> ~/.local   |   PREFIX=/usr/local sudo ./install.sh
set -e
here="$(cd "$(dirname "$0")" && pwd)"
P="${PREFIX:-$HOME/.local}"
install -Dm755 "$here/bin/trippy" "$P/bin/trippy"
mkdir -p "$P/share/trippy" && rm -rf "$P/share/trippy/assets" && cp -R "$here/share/trippy/assets" "$P/share/trippy/assets"
install -Dm644 "$here/share/trippy.png" "$P/share/icons/hicolor/512x512/apps/trippy.png"
install -Dm644 "$here/share/trippy.desktop" "$P/share/applications/trippy.desktop"
install -Dm644 "$here/share/io.github.noisyloop.trippy.metainfo.xml" "$P/share/metainfo/io.github.noisyloop.trippy.metainfo.xml"
command -v update-desktop-database >/dev/null && update-desktop-database "$P/share/applications" 2>/dev/null || true
echo "Installed to $P  (make sure $P/bin is on your PATH). Run: trippy"
INST
cat > "$D/uninstall.sh" <<'UN'
#!/bin/sh
P="${PREFIX:-$HOME/.local}"
rm -rf "$P/bin/trippy" "$P/share/trippy" "$P/share/applications/trippy.desktop" \
  "$P/share/icons/hicolor/512x512/apps/trippy.png" "$P/share/metainfo/io.github.noisyloop.trippy.metainfo.xml"
echo "Removed TRIPPY from $P (saves in ~/.local/share/trippy are kept)."
UN
chmod +x "$D/install.sh" "$D/uninstall.sh"
tar -C "$STAGE" -czf "$OUT" TRIPPY
echo "wrote $OUT"
