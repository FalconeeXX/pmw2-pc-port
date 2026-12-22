# Pac-Man World 2 — Native PC Port & Modding Guide

## Avvio rapido
Apri `PMW2_Launcher.exe` nella cartella estratta. Seleziona la tua ISO europea PAL (SCES-50888) e premi Play. Il gioco richiede OpenGL 3.3.

### Controlli rapidi in gioco
- **F9** — Alterna proporzioni originali / 16:9 widescreen a tutto schermo
- **F10** — Mostra o nasconde Render (fotogrammi aggiornati), Game (ritmo PAL a 50 Hz) e Window (presentazioni della finestra, massimo 60 FPS)
- **F11** — Attiva / disattiva Fullscreen
- **F12** — Salva una cattura in `logs/pmw2_screenshot.png`

### Configurazione (`pmw2_config.ini`)
Modifica `pmw2_config.ini` per cambiare:
- `width = 2560`, `height = 1440` (dimensioni della finestra di gioco)
- `target_fps = 60` (limite predefinito e massimo). Puoi impostare un limite inferiore. I vecchi valori `0` e quelli superiori a 60 usano il massimo.
- `gpu_scale = 2` (da 1 a 4). La modalità software è disattivata anche nei vecchi INI.
- `fullscreen = 0` / `1`
- `widescreen_stretch = 1` / `0`
- `bilinear_filter = 1` / `0`

---

## Come installare o creare Mod (`mods/`)

Il runtime intercetta automaticamente sia le letture **CD/DVD (`sceCdSearchFile`)** sia il **Virtual File System (`sceOpen`)**.
Ogni volta che il gioco cerca un file (es. `LEVELS/FOREST1E.RAR`, `MUSIC/...`, `SUBTITLE/...`), controlla **prima** la cartella:

```
.\mods\
```

Se il file esiste lì (mantenendo lo stesso percorso relativo di `game_data\`), viene caricato **al posto di quello originale** senza dover mai toccare l'ISO!

### File sciolti e nuovi asset

1. Nella sezione `[modding]` di `pmw2_config.ini` imposta `enable_mods = 1`. Imposta anche `dump_archive_filelist = 1` per registrare in `logs/pmw2_assets.txt` i percorsi richiesti durante la sessione.
2. Metti il file modificato in `mods/unpacked/`, riproducendo il percorso relativo dell'asset. Per esempio, usa `mods/unpacked/pacman/pacman-2footjump.amf`.
3. Avvia la scena che usa l'asset. Consulta `logs/pmw2_latest.log` per il messaggio `[PMW2][MOD] Overrode archive asset`.

Puoi aggiungere un file nuovo in `mods/unpacked/`. Il runtime lo carica quando il gioco richiede quel percorso e scrive `[PMW2][MOD] Loaded NEW custom asset`. Un riferimento da una scena o da uno script deve comunque richiedere il file. Usa il formato previsto dal gioco e tieni conto dello spazio disponibile nel pool di memoria degli archivi.

### Archivi di livello

Per sostituire un archivio esistente, metti la copia modificata in `mods/LEVELS/` usando il nome originale, per esempio `FOREST1E.RAR`. Per avviare un livello aggiuntivo nello slot 50 usa un nome distinto, senza estensione, nel campo `start_level`. La prova verificata con `start_level = forest1x` richiede entrambi i file.

- `mods/LEVELS/FOREST1X.RAR` per la scena.
- `mods/LEVELS/FLREST1X.RAR` per la schermata di caricamento. Il gioco ricava il nome sostituendo la seconda lettera con `L` in questo caso.

Il log registra `[MOD][CD] Override` per entrambi gli archivi. Se parti da una scena esistente, conserva la struttura interna dei dati e prova ogni modifica nel livello.

### Avvio per i test

- `start_level = -1` in `pmw2_config.ini` ripristina l'avvio normale.
- `start_level = 26` avvia direttamente Pac-Village. Gli ID 6–20 corrispondono ai labirinti indicizzati nella build PAL.
- `skip_intro_movies = 1` salta i filmati introduttivi durante lo sviluppo.
