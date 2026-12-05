#!/bin/bash
set -e
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
INSTALL_DIR="$HOME/.local/share/FL-DSP-Studio"
DESKTOP_DIR="$(xdg-user-dir DESKTOP 2>/dev/null || echo "$HOME/Desktop")"
APP_MENU_DIR="$HOME/.local/share/applications"

if command -v zenity >/dev/null 2>&1; then
    CHOICES=$(zenity --list --checklist \
        --title="Installazione FL-DSP Studio" \
        --text="Seleziona le opzioni di installazione:" \
        --width=480 --height=260 \
        --column="Scegli" --column="Opzione" --column="Descrizione" \
        TRUE "DESKTOP" "Crea icona sul Desktop (FL-DSP Studio)" \
        FALSE "AI" "Installa Estensione Demucs AI (~2 GB)" \
        --separator="|") || exit 0
else
    CHOICES="DESKTOP"
fi

mkdir -p "$INSTALL_DIR" "$APP_MENU_DIR"
cp "$SCRIPT_DIR/FL_DSP_Studio" "$INSTALL_DIR/"
cp -r "$SCRIPT_DIR/assets" "$INSTALL_DIR/"
chmod +x "$INSTALL_DIR/FL_DSP_Studio"

DESKTOP_ENTRY="[Desktop Entry]
Version=1.0
Type=Application
Name=FL-DSP Studio
Comment=Workstation Audio DSP, Equalizzatore e Stem Splitter AI
Exec=$INSTALL_DIR/FL_DSP_Studio
Path=$INSTALL_DIR
Icon=$INSTALL_DIR/assets/icon.png
Terminal=false
Categories=AudioVideo;Audio;"

echo "$DESKTOP_ENTRY" > "$APP_MENU_DIR/FL-DSP-Studio.desktop"
chmod +x "$APP_MENU_DIR/FL-DSP-Studio.desktop"

if [[ "$CHOICES" == *"DESKTOP"* ]] && [ -d "$DESKTOP_DIR" ]; then
    echo "$DESKTOP_ENTRY" > "$DESKTOP_DIR/FL-DSP-Studio.desktop"
    chmod +x "$DESKTOP_DIR/FL-DSP-Studio.desktop"
fi

if [[ "$CHOICES" == *"AI"* ]]; then
    if command -v zenity >/dev/null 2>&1; then
        (pip install --user demucs torchcodec soundfile || pip3 install --user demucs torchcodec soundfile) | \
        zenity --progress --pulsate --auto-close --title="FL-DSP Studio" --text="Installazione motore Demucs AI (~2 GB) in corso..."
    else
        pip install --user demucs torchcodec soundfile || pip3 install --user demucs torchcodec soundfile
    fi
fi

if command -v zenity >/dev/null 2>&1; then
    zenity --info --title="Installazione Completata" --text="FL-DSP Studio installato con successo!"
fi
