# FL-DSP Studio (C++17)

Workstation audio open-source multipiattaforma (**Windows 10/11** e **Linux**) sviluppata in **C++17**, **Dear ImGui**, **ImPlot**, **KissFFT** e **miniaudio**.

## Download e Installazione (Windows & Linux)
Vai nella sezione **[Releases](../../releases/latest)** a destra di questa pagina per scaricare l'installer grafico per il tuo sistema operativo:

### Windows (10 / 11 - 64-bit)
1. Scarica **`FL-DSP-Studio-Setup-x64.exe`**.
2. Avvialo con un doppio clic *(se compare Windows SmartScreen, clicca su **Ulteriori informazioni** → **Esegui comunque**)*.
3. Segui la procedura guidata scegliendo se creare l'icona **`FL-DSP Studio`** sul Desktop e se installare anche l'**Estensione Demucs AI (~2 GB)** *(installabile anche in seguito dal menu **Estensioni** dell'app)*.

### Linux (Ubuntu / Xubuntu / Debian - 64-bit)
1. Scarica **`FL-DSP-Studio-Setup-Linux`**.
2. Abilita i permessi di esecuzione (`chmod +x FL-DSP-Studio-Setup-Linux` oppure *Tasto destro → Proprietà → Permessi → Consenti l'esecuzione*) e avvialo per aprire la procedura guidata grafica.

---

## Funzionalità Principali
- **Analisi DSP in tempo reale:**
  - **Dominio del Tempo $x(t)$:** Visualizzazione forma d'onda prima e dopo l'Hard Clipping ($\pm 1.0$) con playhead interattiva sincronizzata.
  - **Spettro di Ampiezza $|X(f)|$ [dB]:** Analisi FFT in scala logaritmica con curva EQ sovrapposta e limite di Nyquist ($f_s/2$).
  - **Spettro di Fase $\angle X(f)$:** Andamento della fase in radianti su tutto lo spettro udibile.
- **Mixer & Equalizzatore Parametrico a 5 Bande:**
  - Manopole rotanti per **Volume Master** (con lettura in dB) e **Velocità (Speed)** con filtro Anti-Aliasing automatico.
  - Equalizzatore a 5 bande (`50 Hz`, `150 Hz`, `800 Hz`, `3.5 kHz`, `11 kHz`).
- **Stem Splitter (Frequenze FFT & Demucs AI):**
  - Separazione istantanea in 4 bande di frequenza oppure separazione neurale in 4 strumenti (`Drums`, `Bass`, `Vocals`, `Other`) tramite **Meta Demucs AI** (installabile con 1 clic dal setup o dal menu **Estensioni**).
  - Mixer dedicato per ogni traccia con **Mute**, **Solo**, **Volume**, **Panning Stereo L/R**, esplosione in sotto-componenti (`Kick`, `Snare`, `Hi-Hat`) ed esportazione `.wav`.
- **Plugin Compressore Dinamico:**
  - Parametri `Threshold`, `Ratio`, `Attack`, `Release`, `Make-up Gain` e grafico dedicato della **Gain Reduction [dB]**.

---

## Compilazione dai Sorgenti

### Su Linux
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
./build/FL_DSP_Studio
```

### Cross-compilazione da Linux a Windows (MinGW-w64)
```bash
cmake -B build_win -DCMAKE_TOOLCHAIN_FILE=mingw-w64.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build_win -j4
```
