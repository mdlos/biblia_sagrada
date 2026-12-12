# Maintainer: Marcio de Arruda Fonseca <mdlos@github.com>
pkgname=bible-ptbr
pkgver=0.3.0
pkgrel=1
pkgdesc="Bíblia Sagrada Offline em Português com Áudio Neural (Piper TTS), 6 Traduções, Dicionário, Quiz, Linha do Tempo e Templo 3D"
arch=('x86_64')
url="https://github.com"
license=('GPL-3.0-or-later')
depends=('gtk4' 'libadwaita' 'webkitgtk-6.0' 'json-glib' 'glib2' 'libgda6' 'libzip' 'libxml2' 'libpeas-2' 'gstreamer' 'gst-plugins-good' 'sqlite' 'pipewire' 'espeak-ng')
makedepends=('meson' 'ninja' 'gcc' 'pkgconf' 'itstool' 'gettext')
source=()

build() {
  cd "$startdir"
  rm -rf build-pkg
  meson setup build-pkg --prefix=/usr -Dc_args="-Wno-error=strict-prototypes"
  ninja -C build-pkg
}

package() {
  cd "$startdir"
  DESTDIR="$pkgdir" ninja -C build-pkg install
}
