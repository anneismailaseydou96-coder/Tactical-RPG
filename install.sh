#!/bin/bash
# ==============================================================================
# SCRIPT D'INSTALLATION — Tactical RPG 3D + Raylib
# ==============================================================================
# Exécuter UNE SEULE FOIS avant la première compilation.
# Usage : chmod +x install.sh && ./install.sh
# ==============================================================================

set -e  # Arrêt si une commande échoue

echo "╔══════════════════════════════════════════╗"
echo "║   Installation Tactical RPG 3D + Raylib  ║"
echo "╚══════════════════════════════════════════╝"

# ── Détection de l'OS ─────────────────────────────────────────────────────────
OS=$(uname)

if [ "$OS" = "Linux" ]; then
    echo "🐧 Linux détecté"
    echo "📦 Installation des dépendances système..."
    sudo apt-get update -qq
    sudo apt-get install -y \
        build-essential git \
        libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev \
        libxi-dev libxext-dev libgl1-mesa-dev libglu1-mesa-dev

elif [ "$OS" = "Darwin" ]; then
    echo "🍎 macOS détecté"
    if ! command -v brew &>/dev/null; then
        echo "❌ Homebrew requis. Installez-le depuis https://brew.sh"
        exit 1
    fi
    echo "📦 Installation des dépendances via Homebrew..."
    brew install git cmake

else
    echo "⚠️  OS non reconnu ($OS). Continuez manuellement."
fi

# ── Téléchargement et compilation de raylib ───────────────────────────────────
RAYLIB_DIR="./raylib"

if [ -d "$RAYLIB_DIR" ]; then
    echo "ℹ️  Dossier raylib déjà présent — skip du clone"
else
    echo "📥 Téléchargement de raylib 5.0..."
    git clone --depth 1 --branch 5.0 https://github.com/raysan5/raylib.git "$RAYLIB_DIR"
fi

echo "🔨 Compilation de raylib..."
cd "$RAYLIB_DIR/src"
if [ "$OS" = "Darwin" ]; then
    make PLATFORM=PLATFORM_DESKTOP
else
    make PLATFORM=PLATFORM_DESKTOP
fi
cd ../..

echo ""
echo "╔══════════════════════════════════════════╗"
echo "║   Raylib compilé avec succès!            ║"
echo "║                                          ║"
echo "║   Pour lancer le jeu :                   ║"
echo "║     make run                             ║"
echo "║                                          ║"
echo "║   Pour la version console :              ║"
echo "║     make console && ./tactical_rpg_console║"
echo "╚══════════════════════════════════════════╝"
