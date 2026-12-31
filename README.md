# MorphDrum per Windows

La drum machine MorphDrum come programma autonomo: si apre con un doppio clic e suona senza Max e senza Live, con il driver audio che scegli (ASIO, Windows Audio, DirectSound).

![MorphDrum](docs/img/MorphDrum.png)

Suoni, pattern, interfaccia e Launchpad sono quelli di [MorphDrum per Max](https://github.com/cexmax72/cex_morph_drum): il programma esegue gli stessi script e lo stesso motore audio. La guida ai comandi è in quel README; qui ci sono ciò che cambia e la mappa del Launchpad.

## Avvio

Scarica `MorphDrum-Windows.zip` dall'[ultima release](https://github.com/cexmax72/cex_morphdrum_app/releases/latest), estrailo e apri `MorphDrum.exe`. Non si installa niente. Il programma non è firmato, quindi Windows può mostrare un avviso. La prima volta parte con l'audio di Windows e mostra la finestra **Audio and MIDI**; poi ricorda scheda, porte, finestra e pattern.

## Audio e MIDI

Si apre dal tasto a destra di Launchpad, che mostra driver, frequenza e buffer (rosso = l'audio non funziona).

![Audio and MIDI](docs/img/Audio_and_MIDI.png)

- **Driver**: ASIO, Windows Audio (anche esclusivo o a bassa latenza), DirectSound. Con ASIO, se una scheda non risponde il programma prova da solo la successiva.
- **Buffer**: più è piccolo, più il suono è immediato. Se senti scricchiolii, aumentalo.
- **ASIO panel** apre il pannello del driver. **Test tone** fa sentire un suono di prova.
- Se la scheda è occupata o scollegata, un avviso lo dice, il pattern continua muto e **Try again** riprova.
- **Notes from**: la porta MIDI che suona le otto voci, da C1 a G1. La porta del Launchpad non compare.
- **Launchpad**: Launchpad Mini MK3, riconosciuto da solo quando è collegato. Lo può usare un programma alla volta: chiudi Live o Max, o spegnilo lì.

### Clock MIDI

**MIDI clock** fa seguire il tempo di un altro strumento. Con **Follow** segue anche Start, Stop e Continue; con **Ignore** segue solo il tempo e parti tu con Play, al primo impulso. Senza clock in arrivo compare *no clock* e il pattern aspetta.

## Launchpad e aiuto

Il tasto **?** in alto a destra, o **F1**, apre la guida ai controller: una pagina per ogni layout del Launchpad, una su come cambiare il numero di step e una per il Roto-Control. Si chiude con Close, Esc o un clic fuori.

![Layout A: passi](docs/img/Help_layout_A.png)

![Layout B: esecuzione](docs/img/Help_layout_B.png)

![Numero di step](docs/img/Help_steps.png)

## Roto-Control

Il Melbourne Instruments **Roto-Control** regola i motori di sintesi: gli 8 pulsanti scelgono la voce, le manopole ne cambiano i suoni e le frecce **< >** cambiano pagina.

![Roto-Control](docs/img/Help_roto.png)

| Pagina | Manopole 1–8 |
|---|---|
| **1** | Pitch · Sweep · Time · Decay · FM · Ratio · Noise · Cutoff |
| **2** | Gate · Drive · Pan · Level della voce, poi Morph · Mutate · Room · Width di tutto |

Le manopole sono motorizzate: vanno da sole sul valore giusto quando cambi voce, richiami uno snapshot o usi il mouse. Pitch, Sweep e Pan vanno per numeri interi; per i valori più fini c'è il mouse.

**La prima volta** va caricato il setup sul controller, con l'app ROTO-SETUP:

1. Nel programma premi **?**, poi **Roto-Control** e **Save setup file** (è anche in [scripts/roto_setup.json](scripts/roto_setup.json)).
2. Metti il Roto-Control in modo **MIDI** e scegli un setup **vuoto**: l'importazione sostituisce quello in uso.
3. In ROTO-SETUP: **File > Import**. Se chiede di sovrascrivere un setup che ti serve, premi Cancel e scegline un altro.
4. Chiudi ROTO-SETUP e accendi **Roto-Control** nella finestra Audio and MIDI.

Usa i canali MIDI 12 e 11, CC 70–77 per le manopole e 80–87 per i pulsanti.

## Registrazione

**Rec** registra in WAV ciò che esce, nella cartella `Musica\MorphDrum` (si cambia). Ogni volta crea un file nuovo.

- **At once** comincia subito e finisce quando premi di nuovo Rec.
- **With Play** aspetta Play e finisce con Stop.
- **Stop after** chiude il file dopo 8, 16, 32 o 64 battute esatte: comodo per i loop.

## File

**Open** e **Save** usano gli stessi file `.json` della versione Max, nei due sensi. Puoi anche trascinare un file sulla finestra. **Export MIDI** scrive il pattern come clip.

Tasti: Spazio = Play / Stop, Ctrl+O = Open, Ctrl+S = Save, F1 = guida ai controller, Esc = chiude impostazioni o guida.

## Compilare

Servono Visual Studio Build Tools 2022 con CMake e Ninja, e JUCE 9.0.6 (si scarica da solo, oppure `-DCEX_JUCE_DIR=<cartella>`).

```
cmake -S . -B C:\build\cex_morphdrum_app -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build C:\build\cex_morphdrum_app --target MorphDrum
```

## Licenza

GNU AGPL v3 (`LICENSE`), come la versione aperta di JUCE. Gli altri autori sono nei [crediti](docs/CREDITI.md). ASIO is a trademark and software of Steinberg Media Technologies GmbH.
