# MorphDrum standalone – scheda di progetto

Stato (31/12/2026): v1.1.0 (Roto-Control). La v1.0.0 costruita e provata dall'utente, tutto ok, Launchpad compreso. Finestra di aiuto e icona aggiunte il 31/12/2026, provate, ok. Roto-Control aggiunto il 31/12/2026 e provato dall'utente, ok. Repository: https://github.com/cexmax72/cex_morphdrum_app (ramo `main`).

## Com'è fatto

| File | Compito |
|---|---|
| `scripts/md_*.js`, `dsp/Seq.h Voice.h Space.h` | copie dalla versione Max: **non modificarle**, si riprendono con `node tools/aggiorna.js` (`--check` controlla) |
| `src/app.js` | ciò che Max dà agli script: buffer, Task, File, mgraphics, e la barra in alto propria del programma |
| `src/Host.h` | esegue gli script (QuickJS di JUCE, `juce_javascript`) |
| `src/Core.h` | motore audio, trasporto, clock MIDI (DLL), registrazione |
| `src/Audio.h` | scheda audio, porte MIDI, Launchpad, file WAV |
| `src/Help.h`, `scripts/launchpad_map.json` | finestra di aiuto (tasto ? o F1). Il disegno viene da `launchpad.svg` della versione Max: se cambia la mappa, là `genera_schema_launchpad.js`, qui `aggiorna.js`; i testi si aggiornano a mano in `Help.h` |
| `src/roto.js`, `scripts/roto_setup.json` | Roto-Control: tabelle delle pagine e script. Se cambiano le tabelle, `node tools/genera_roto_setup.js` riscrive il setup da importare |
| `icon/` | icona dell'exe, disegnata da `genera_icona.js` |
| `src/Stage.h`, `Settings.h`, `Main.cpp` | finestra, impostazioni (proposta 1 del mockup), collegamenti |

- Un cambio a pattern, interfaccia o Launchpad si fa nella versione Max, poi `aggiorna.js` e si ricompila.
- Dati in `%APPDATA%\Cex\MorphDrum` (`settings.xml`, `MorphDrum_last.json`, `errors.txt` se uno script sbaglia). `--data=<cartella>` li sposta, per le prove.
- Senza scheda audio un thread fa avanzare il pattern.
- **Launchpad:** ha due porte. Si usa la seconda (`MIDIIN2` / `MIDIOUT2`); la prima è quella per le DAW, accende le luci ma non manda i pad (difetto corretto il 31/12/2026, `rank` in `Audio.h`).
- **Risposte al Launchpad:** `toPad()` in `app.js` le fa entrare dal primo ingresso anche mentre si preme un pad. Prima lo script le scartava (`if (inlet) return`) e luci e valori restavano vecchi: voce, mute, Burst, A/B/Live, numero di step.
- **Roto-Control** (31/12/2026, richiesto dall'utente; solo nello standalone): modo MIDI, CC a 7 bit, pagina 1 = canale 12, pagina 2 = canale 11 (GenPerf usa 13–16). Lo script legge lo stato del motore ogni 40 ms e manda solo ciò che cambia. Dopo un movimento a mano la manopola resta libera per 300 ms. Sweep e Pan hanno lo zero esatto a 64, con tacca nel setup. L'import di ROTO-SETUP scrive nel setup **in uso** sul controller, qualunque sia `index` nel file.
- La porta MIDI salvata nei file della versione Max viene ignorata: qui è un'impostazione del programma.

## Prove

- `morphdrum_test <cartella> [stato.json]`: ritmo contro il modello, file, clock con jitter, Rec, Launchpad simulato, peso.
- `morphdrum_test --pads <cartella>`: preme tutti i tasti del Launchpad e scrive che cosa cambia, luci comprese.
- `MorphDrumUiTest --data=<cartella>`: il programma preme i propri comandi e salva immagini. Apre Launchpad e scheda ASIO veri; alla fine rimette la Focusrite a 44,1 kHz e 128 campioni.
- `tests/max_confronto.js`: stesso stato in Max e qui, 10 secondi. Risultato: livelli uguali entro 0,012 dB in media, senza rumore e senza Mutate.

Provato il 31/12/2026: Focusrite USB ASIO a 64 e 128 campioni, 44,1 e 96 kHz; driver Thunderbolt senza scheda (avviso giusto); Launchpad aperto e rilasciato. Consumo: circa 5 % di un core a riposo, 20 % mentre suona.

Launchpad vero: risponde al programma sulla porta giusta; un messaggio di Steps + messo in quella porta cambia gli step.

Roto-Control: due pagine provate in simulazione (`morphdrum_test`); la porta vera si apre e si rilascia dal programma. Il mapping è nei setup 1 e 2 (`MORPHDRUM`) del controller, scritto via USB e riletto il 31/12/2026. Manopole, pulsanti e motori provati dall'utente, ok.

Non provato: clock e note MIDI da uno strumento vero, scheda staccata mentre suona.

## Release

Compila, `node tools/fai_dist.js`, note in `docs/release/<tag>.md`, commit e push, poi push del tag `v*`: GitHub Actions crea la release con `dist/MorphDrum-Windows.zip`.
