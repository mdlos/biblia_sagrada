#!/bin/bash

set -e

APP_PATH="dist/Bible.app"
BINARY_PATH="$APP_PATH/Contents/MacOS/Bible"
LIB_DEST_DIR="$APP_PATH/Contents/Frameworks"

echo "Criando pasta para armazenar bibliotecas locais..."
mkdir -p "$LIB_DEST_DIR"

echo "Coletando dependências do Homebrew/Sistema para o GTK4..."
# Usa otool para listar dependências e filtra apenas as que vêm do Homebrew/local (evita as do sistema Apple)
LIBS=$(otool -L "$BINARY_PATH" | awk '{print $1}' | grep -E '^/(opt|usr/local|Library)')

for LIB in $LIBS; do
    LIB_NAME=$(basename "$LIB")

    # Copia a biblioteca física para dentro do App Bundle se ela ainda não estiver lá
    if [ ! -f "$LIB_DEST_DIR/$LIB_NAME" ]; then
        cp "$LIB" "$LIB_DEST_DIR/"
        # Garante permissão de escrita para podermos alterar a dylib
        chmod 755 "$LIB_DEST_DIR/$LIB_NAME"

        # Altera a identidade interna da própria biblioteca copiada
        install_name_tool -id "@executable_path/../Frameworks/$LIB_NAME" "$LIB_DEST_DIR/$LIB_NAME"
    fi

    # Altera o apontamento no executável principal para o caminho relativo correto
    install_name_tool -change "$LIB" "@executable_path/../Frameworks/$LIB_NAME" "$BINARY_PATH"
done

echo "Corrigindo dependências cruzadas entre as próprias bibliotecas (.dylib)..."
# Repete o processo para dependências que uma biblioteca tem da outra
for COPIED_LIB in "$LIB_DEST_DIR"/*.dylib; do
    if [ -f "$COPIED_LIB" ]; then
        INTERNAL_LIBS=$(otool -L "$COPIED_LIB" | awk '{print $1}' | grep -E '^/(opt|usr/local|Library)')
        for INT_LIB in $INTERNAL_LIBS; do
            INT_LIB_NAME=$(basename "$INT_LIB")
            install_name_tool -change "$INT_LIB" "@executable_path/../Frameworks/$INT_LIB_NAME" "$COPIED_LIB"
        done
    fi
done

echo "Dependências corrigidas com sucesso!"
