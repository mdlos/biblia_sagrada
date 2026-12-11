#!/bin/bash

set -e

# Update everything
pacman --noconfirm -Suy

# Install the required packages
pacman --noconfirm -S --needed \
    base-devel \
    git \
    ${MINGW_PACKAGE_PREFIX}-adwaita-icon-theme \
    ${MINGW_PACKAGE_PREFIX}-appstream \
    ${MINGW_PACKAGE_PREFIX}-atk \
    ${MINGW_PACKAGE_PREFIX}-cairo \
    ${MINGW_PACKAGE_PREFIX}-cc \
    ${MINGW_PACKAGE_PREFIX}-ccache \
    ${MINGW_PACKAGE_PREFIX}-desktop-file-utils \
    ${MINGW_PACKAGE_PREFIX}-gdk-pixbuf2 \
    ${MINGW_PACKAGE_PREFIX}-gettext-tools \
    ${MINGW_PACKAGE_PREFIX}-glib2 \
    ${MINGW_PACKAGE_PREFIX}-gobject-introspection \
    ${MINGW_PACKAGE_PREFIX}-graphene \
    ${MINGW_PACKAGE_PREFIX}-gtk4 \
    ${MINGW_PACKAGE_PREFIX}-libadwaita \
    ${MINGW_PACKAGE_PREFIX}-sqlite3 \
    ${MINGW_PACKAGE_PREFIX}-libxml2 \
    ${MINGW_PACKAGE_PREFIX}-libgda \
    ${MINGW_PACKAGE_PREFIX}-libzip \
    ${MINGW_PACKAGE_PREFIX}-meson \
    ${MINGW_PACKAGE_PREFIX}-pango \
    ${MINGW_PACKAGE_PREFIX}-pkgconf \
    ${MINGW_PACKAGE_PREFIX}-python-gobject \
    ${MINGW_PACKAGE_PREFIX}-shared-mime-info \
    ${MINGW_PACKAGE_PREFIX}-ntldd-git \
    ${MINGW_PACKAGE_PREFIX}-python \
    ${MINGW_PACKAGE_PREFIX}-toolchain

mkdir -p _ccache
export CCACHE_BASEDIR="$(pwd)"
export CCACHE_DIR="${CCACHE_BASEDIR}/_ccache"

# Build
ccache --zero-stats
ccache --show-stats
export CCACHE_DISABLE=true

meson setup _build
unset CCACHE_DISABLE

ninja -C _build
ccache --show-stats

# 1. Instala o aplicativo de forma isolada na pasta 'dist' na raiz do projeto
# O Meson vai criar a estrutura correta (bin/, share/, etc.) lá dentro
meson install -C _build --destdir ../dist

# 2. Clona a ferramenta oficial de deploy do MSYS2 para juntar as DLLs do GTK4
# Esse script copia automaticamente todas as dependências lendo os binários
cd dist

python3 -c "
import os, subprocess, shutil

# Baseado no log do seu meson install, a estrutura gerada usa o prefixo msys64/ucrt64/bin
exe_path = 'msys64/ucrt64/bin/bible.exe'
bin_dir = 'msys64/ucrt64/bin'

# Fallback caso a estrutura msys64 não exista na raiz de dist
if not os.path.exists(exe_path):
    exe_path = 'bin/bible.exe'
    bin_dir = 'bin'

def get_deps(path):
    try:
        out = subprocess.check_output(['ntldd', '-R', path], text=True)
        # Limpa e filtra apenas dependências válidas do ambiente ucrt64
        deps = []
        for line in out.splitlines():
            if '=>' in line and 'ucrt64' in line:
                part = line.split('=>')[1].split('(')[0].strip()
                if part and not part.startswith('not found'):
                    deps.append(part)
        return deps
    except Exception as e:
        print(f'Erro ao rodar ntldd: {e}')
        return []

print('Iniciando mapeamento e cópia de DLLs do GTK4...')
if os.path.exists(exe_path):
    for dll in get_deps(exe_path):
        # Normaliza caminhos virtuais do MSYS para caminhos nativos do Windows
        if dll.startswith('/ucrt64'):
            dll_real = dll.replace('/ucrt64', 'C:/msys64/ucrt64')
        else:
            dll_real = dll

        if os.path.exists(dll_real):
            dst_file = os.path.join(bin_dir, os.path.basename(dll_real))

            # VALIDAÇÃO: Se o arquivo de origem for igual ao de destino, ignora a cópia
            if os.path.exists(dst_file) and os.path.samefile(dll_real, dst_file):
                print(f'Ignorando (já está no destino): {dll_real}')
                continue

            print(f'Copiando: {dll_real} -> {bin_dir}')
            shutil.copy(dll_real, bin_dir)
else:
    print(f'Erro crítico: Executável não encontrado em {exe_path}')
"

if [ -d "msys64/ucrt64" ]; then
    cp -r msys64/ucrt64/* .
    rm -rf msys64
elif [ -d "ucrt64" ]; then
    cp -r ucrt64/* .
    rm -rf ucrt64
fi

mkdir -p share/glib-2.0/schemas
cp -r /ucrt64/share/glib-2.0/schemas/* share/glib-2.0/schemas/ || true
glib-compile-schemas share/glib-2.0/schemas/ || true

mkdir -p share/icons
cp -r /ucrt64/share/icons/Adwaita share/icons/ || true
cp -r /ucrt64/share/icons/hicolor share/icons/ || true

echo "Copiando componentes e providers do Libgda..."

# 1. Copia as DLLs dos providers (incluindo o SQLite) mantendo a estrutura de pastas que o Libgda espera
mkdir -p lib/libgda-6.0/providers
cp -r /ucrt64/lib/libgda-6.0/providers/* lib/libgda-6.0/providers/ 2>/dev/null || true

mkdir -p share/libgda-6.0
cp -r /ucrt64/share/libgda-6.0/* share/libgda-6.0/ 2>/dev/null || true

# 2. Copia os arquivos de configuração globais do Libgda (importante para que ele inicialize corretamente)
mkdir -p etc/libgda-6.0
cp -r /ucrt64/etc/libgda-6.0/* etc/libgda-6.0/ 2>/dev/null || true
