#!/usr/bin/env bash
set -e

PKG_NAME="bible-ptbr"
PKG_VER="0.4.3"
ARCH="amd64"
STAGE_DIR="$(pwd)/dist/stage"

echo "=== Gerando pacote portátil (.tar.xz) e pacote Debian (.deb) autocontido ==="
rm -rf dist
mkdir -p "$STAGE_DIR" dist

meson setup build-dist --prefix=/usr -Dc_args="-Wno-error=strict-prototypes"
ninja -C build-dist
DESTDIR="$STAGE_DIR" ninja -C build-dist install

# Embute a libgda-6.0 e o provedor SQLite para funcionar direto no Ubuntu/Debian sem precisar compilar
mkdir -p "$STAGE_DIR/usr/lib/bible/gda-providers"
if [ -d "libgda-6.0" ]; then
  find libgda-6.0 -maxdepth 2 -name "libgda-6.0.so*" -exec cp -a {} "$STAGE_DIR/usr/lib/bible/" \;
  find libgda-6.0 -maxdepth 3 -name "*sqlite*.so*" -exec cp -a {} "$STAGE_DIR/usr/lib/bible/gda-providers/" \;
else
  cp -a /usr/lib/libgda-6.0.so* "$STAGE_DIR/usr/lib/bible/" 2>/dev/null || true
  cp -a /usr/lib/libgda-6.0/providers/*sqlite* "$STAGE_DIR/usr/lib/bible/gda-providers/" 2>/dev/null || true
fi

# Cria wrapper no /usr/bin/bible que aponta LD_LIBRARY_PATH e LIBGDA_PLUGIN_DIR para as libs embutidas
mv "$STAGE_DIR/usr/bin/bible" "$STAGE_DIR/usr/bin/bible-bin"
cat << 'WRAP' > "$STAGE_DIR/usr/bin/bible"
#!/usr/bin/env sh
export LD_LIBRARY_PATH="/usr/lib/bible:/usr/local/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH}"
export LIBGDA_PLUGIN_DIR="/usr/lib/bible/gda-providers"
exec /usr/bin/bible-bin "$@"
WRAP
chmod +x "$STAGE_DIR/usr/bin/bible"

# 1. Gera arquivo compactado portátil (funciona em qualquer distro)
tar -cJf "dist/${PKG_NAME}-${PKG_VER}-linux-x86_64.tar.xz" -C "$STAGE_DIR" .
echo "[OK] Pacote portátil gerado em: dist/${PKG_NAME}-${PKG_VER}-linux-x86_64.tar.xz"

# 2. Gera pacote .deb autocontido (sem exigir libgda-6.0 do apt)
DEB_DIR="dist/${PKG_NAME}_${PKG_VER}_${ARCH}"
mkdir -p "${DEB_DIR}/DEBIAN"
cp -a "$STAGE_DIR"/* "${DEB_DIR}/"

cat << CTRL > "${DEB_DIR}/DEBIAN/control"
Package: ${PKG_NAME}
Version: ${PKG_VER}
Section: education
Priority: optional
Architecture: ${ARCH}
Depends: libgtk-4-1, libadwaita-1-0, libwebkitgtk-6.0-4, libjson-glib-1.0-0, libzip4 | libzip5, libxml2, libpeas-2-0, libgstreamer1.0-0, sqlite3, pipewire-bin, espeak-ng
Maintainer: Marcio de Arruda Fonseca <mdlos@github.com>
Description: Bíblia Sagrada Offline em Português (Traduções, Áudio Neural Piper TTS, Dicionário, Quiz e Templo 3D)
CTRL

cat << 'POST' > "${DEB_DIR}/DEBIAN/postinst"
#!/bin/sh
set -e
echo "/usr/lib/bible" > /etc/ld.so.conf.d/bible-ptbr.conf
ldconfig || true
glib-compile-schemas /usr/share/glib-2.0/schemas || true
gtk4-update-icon-cache -q -t -f /usr/share/icons/hicolor || true
update-desktop-database -q /usr/share/applications || true
exit 0
POST
chmod 755 "${DEB_DIR}/DEBIAN/postinst"

if command -v dpkg-deb >/dev/null 2>&1; then
  dpkg-deb --build "${DEB_DIR}"
  echo "[OK] Pacote Debian autocontido gerado em: ${DEB_DIR}.deb"
else
  echo "[INFO] Estrutura .deb pronta em ${DEB_DIR}"
fi

rm -rf build-dist "$STAGE_DIR" "${DEB_DIR}"
