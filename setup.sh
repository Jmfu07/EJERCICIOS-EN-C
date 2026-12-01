#!/usr/bin/env bash
# setup.sh - Prepara el compilador C/C++ en Linux y macOS.
#
# Uso:
#   bash setup.sh        (o ./setup.sh si tiene permiso de ejecucion)
#
# 1. Si g++/clang++ ya esta disponible, no hace nada.
# 2. Si no, detecta el gestor de paquetes y ofrece instalar GCC + gdb.
#    En macOS ofrece instalar las Command Line Tools de Xcode.

set -euo pipefail

echo "=== Setup C/C++ para $(uname -s) ==="

# --- 1. Ya hay compilador? ---
if command -v g++ >/dev/null 2>&1; then
    echo "g++ ya esta disponible:"
    g++ --version | head -n 1
    if command -v gdb >/dev/null 2>&1; then
        echo "gdb tambien esta disponible. Nada que hacer."
    elif command -v lldb >/dev/null 2>&1; then
        echo "lldb disponible (se usa en macOS). Nada que hacer."
    else
        echo "AVISO: no hay depurador (gdb/lldb); F5 no funcionara."
    fi
    echo "Ya puedes compilar con Ctrl+Shift+B en VS Code."
    exit 0
fi

# --- 2. macOS: Command Line Tools ---
if [ "$(uname -s)" = "Darwin" ]; then
    if xcode-select -p >/dev/null 2>&1; then
        echo "Las Command Line Tools ya estan instaladas pero clang++ no se encuentra."
        echo "Prueba: export PATH=\"/usr/bin:\$PATH\" o reinstala con xcode-select --install"
        exit 1
    fi
    echo "No hay compilador. Se instalaran las Command Line Tools de Xcode (clang + lldb)."
    read -r -p "Continuar? (s/n) " resp
    case "$resp" in
        [sSyY]*) xcode-select --install ;;
        *) echo "Cancelado."; exit 1 ;;
    esac
    echo "Cuando termine la instalacion grafica, vuelve a ejecutar este script para verificar."
    exit 0
fi

# --- 3. Linux: detectar gestor de paquetes ---
install_cmd=""
if command -v apt-get >/dev/null 2>&1; then
    install_cmd="sudo apt-get update && sudo apt-get install -y build-essential gdb"
elif command -v dnf >/dev/null 2>&1; then
    install_cmd="sudo dnf install -y gcc-c++ gdb"
elif command -v pacman >/dev/null 2>&1; then
    install_cmd="sudo pacman -S --needed --noconfirm base-devel gdb"
elif command -v zypper >/dev/null 2>&1; then
    install_cmd="sudo zypper install -y gcc-c++ gdb"
elif command -v apk >/dev/null 2>&1; then
    install_cmd="sudo apk add build-base gdb"
else
    echo "No se detecto un gestor de paquetes conocido."
    echo "Instala manualmente GCC (g++), gcc y gdb, y vuelve a ejecutar este script."
    exit 1
fi

echo "No hay compilador. Se ejecutara:"
echo "  $install_cmd"
read -r -p "Continuar? (s/n) " resp
case "$resp" in
    [sSyY]*) eval "$install_cmd" ;;
    *) echo "Cancelado."; exit 1 ;;
esac

# --- 4. Verificar ---
if command -v g++ >/dev/null 2>&1; then
    echo ""
    g++ --version | head -n 1
    echo "Listo! Ya puedes compilar con Ctrl+Shift+B en VS Code."
else
    echo "Algo fallo: g++ sigue sin estar disponible."
    exit 1
fi
