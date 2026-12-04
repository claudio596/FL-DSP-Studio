# FL-DSP Studio (C++17)

Workstation audio open-source multipiattaforma (**Windows** e **Linux**) sviluppata in **C++17**, **Dear ImGui**, **ImPlot**, **KissFFT** e **miniaudio**.

## Download Diretto (Windows & Linux)
Vai nella sezione **[Releases](../../releases/latest)** a destra di questa pagina per scaricare subito il software già compilato:
- **Windows (64-bit):** Scarica `FL-DSP-Studio-Windows-x64.zip`, estrai la cartella e avvia `FL_DSP_Studio.exe`.
- **Linux (Ubuntu/Debian):** Scarica `FL-DSP-Studio-Linux-x64.tar.gz`, estrai e avvia `./FL_DSP_Studio`.

## Funzionalità Principali
- **Analisi DSP in tempo reale:**
  - **Dominio del Tempo $x(t)$:** Visualizzazione forma d'onda prima e dopo l'Hard Clipping ($\pm 1.0$) con playhead interattiva sincronizzata.
  - **Spettro di Ampiezza $|X(f)|$ [dB]:** Analisi FFT in scala logaritmica con curva EQ sovrapposta e limite di Nyquist ($f_s/2$).
  - **Spettro di Fase $\angle X(f)$:** Andamento della fase in radianti su tutto lo spettro udibile.
- **Mixer & Equalizzatore Parametrico a 5 Bande:**
  - Controlli rotanti per **Volume Master** (con lettura in dB) e **Velocità (Speed)** con filtro Anti-Aliasing automatico.
  - Equalizzatore a 5 bande (`50 Hz`, `150 Hz`, `800 Hz`, `3.5 kHz`, `11 kHz`).
- **Stem Splitter (Frequenze FFT & Demucs AI):**
  - Separazione istantanea in 4 bande di frequenza oppure separazione neurale in 4 strumenti (`Drums`, `Bass`, `Vocals`, `Other`) tramite **Meta Demucs AI** (opzionale, se installato nel sistema).
  - Mixer dedicato per ogni traccia con **Mute**, **Solo**, **Volume**, **Panning Stereo L/R**, esplosione in sotto-componenti (`Kick`, `Snare`, `Hi-Hat`) ed esportazione `.wav`.
- **Plugin Compressore Dinamico:**
  - Parametri `Threshold`, `Ratio`, `Attack`, `Release`, `Make-up Gain` e grafico dedicato della **Gain Reduction [dB]**.

## Compilazione dai Sorgenti
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
```
