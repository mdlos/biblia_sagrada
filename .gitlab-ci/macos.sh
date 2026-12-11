#!/bin/bash

set -e

brew install meson ninja gtk4 libadwaita create-dmg pkg-config libgda git sqlite

mkdir dependency && cd dependency/
git clone https://gitlab.gnome.org/teofanesp12/libgorm.git
cd libgorm/
meson setup --prefix=/usr --buildtype=debug --werror _build
cd _build
ninja
ninja test
ninja install
cd ../../../
