#!/usr/bin/env bash
set -e

echo "============================================================"
echo "  Instalador Universal — Bíblia Sagrada (v0.3.0 pt_BR)"
echo "  Autor: Marcio de Arruda Fonseca (https://github.com)"
echo "============================================================"

if [ -f /etc/os-release ]; then
  . /etc/os-release
  DISTRO=$ID
else
  DISTRO="unknown"
fi

echo "[1/4] Detectando distribuição ($DISTRO) e instalando dependências..."

case "$DISTRO" in
  arch|manjaro|endeavouros|garuda)
    sudo pacman -S --needed --noconfirm base-devel meson ninja gcc pkgconf \
      gtk4 libadwaita webkitgtk-6.0 json-glib glib2 libgda6 libzip libxml2 \
      libpeas-2 gstreamer gst-plugins-base gst-plugins-good sqlite pipewire itstool gettext
    ;;
  ubuntu|debian|linuxmint|pop|zorin)
    sudo apt-get update
    sudo apt-get install -y build-essential meson ninja-build pkg-config \
      libgtk-4-dev libadwaita-1-dev libwebkitgtk-6.0-dev libjson-glib-dev \
      libglib2.0-dev libgda-6.0-dev libzip-dev libxml2-dev libpeas-2-dev \
      libgstreamer1.0-dev gstreamer1.0-plugins-base gstreamer1.0-plugins-good \
      sqlite3 pipewire-bin itstool gettext desktop-file-utils appstream
    ;;
  fedora|nobara|rhel|centos)
    sudo dnf install -y gcc gcc-c++ meson ninja-build pkgconf-pkg-config \
      gtk4-devel libadwaita-devel webkitgtk6.0-devel json-glib-devel \
      glib2-devel libgda-devel libzip-devel libxml2-devel libpeas2-devel \
      gstreamer1-devel gstreamer1-plugins-base gstreamer1-plugins-good \
      sqlite pipewire-utils itstool gettext desktop-file-utils libappstream-glib
    ;;
  opensuse*|suse)
    sudo zypper install -y gcc gcc-c++ meson ninja pkg-config \
      gtk4-devel libadwaita-devel webkitgtk6-devel json-glib-devel \
      glib2-devel libgda-6_0-devel libzip-devel libxml2-devel libpeas-devel \
      gstreamer-devel gstreamer-plugins-base gstreamer-plugins-good \
      sqlite3 pipewire-tools itstool gettext-tools desktop-file-utils AppStream
    ;;
  *)
    echo "[AVISO] Distribuição '$DISTRO' não mapeada automaticamente."
    echo "Certifique-se de ter instalados: meson, ninja, gtk4, libadwaita, webkitgtk-6.0, libgda-6.0, libzip, libxml2, libpeas-2, gstreamer, sqlite3 e pipewire."
    ;;
esac

echo "[2/4] Configurando compilação com Meson..."
rm -rf build
meson setup build --prefix=/usr/local -Dc_args="-Wno-error=strict-prototypes"

echo "[3/4] Compilando aplicativo, plugins, Bíblias pt_BR e Piper TTS..."
ninja -C build

echo "[4/4] Instalando no sistema..."
sudo meson install -C build
sudo ldconfig
gsettings set org.temple.Bible locale 'pt_BR' 2>/dev/null || true

echo "============================================================"
echo "  Instalação concluída com sucesso! Execute 'bible' para abrir."
echo "============================================================"
