// Prepara il pacchetto della release: dist/MorphDrum-Windows.zip     Uso: node tools/fai_dist.js   (prima si compila: tools\\compila.cmd MorphDrum)
'use strict';
const fs = require('fs'), os = require('os'), path = require('path'), { execFileSync } = require('child_process');
const ROOT = path.resolve(__dirname, '..'), DIST = path.join(ROOT, 'dist'), EXE = 'C:/build/cex_morphdrum_app/MorphDrum_artefacts/Release/MorphDrum.exe';
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'morphdrum_')), dir = path.join(tmp, 'MorphDrum'), zip = path.join(DIST, 'MorphDrum-Windows.zip');
fs.mkdirSync(dir); fs.mkdirSync(DIST, { recursive: true });
fs.copyFileSync(EXE, path.join(DIST, 'MorphDrum.exe')); fs.copyFileSync(EXE, path.join(dir, 'MorphDrum.exe'));
fs.copyFileSync(path.join(ROOT, 'LICENSE'), path.join(dir, 'LICENSE.txt')); fs.copyFileSync(path.join(ROOT, 'docs/CREDITI.md'), path.join(dir, 'CREDITI.md'));
fs.copyFileSync(path.join(ROOT, 'scripts/roto_setup.json'), path.join(dir, 'MorphDrum_roto_setup.json'));
fs.writeFileSync(path.join(dir, 'LEGGIMI.txt'), `MorphDrum per Windows a 64 bit

Estrai la cartella dove vuoi e apri MorphDrum.exe. Non si installa niente.
Il tasto ? (o F1) apre la guida a Launchpad e Roto-Control.
MorphDrum_roto_setup.json va importato una volta nel Roto-Control con ROTO-SETUP: scegli prima un setup vuoto, l'importazione sostituisce quello in uso.
Impostazioni e pattern restano in %APPDATA%\\Cex\\MorphDrum.

Guida e codice sorgente: https://github.com/cexmax72/cex_morphdrum_app
Licenza: GNU AGPL v3 (LICENSE.txt). Crediti: CREDITI.md
`.replace(/\n/g, '\r\n'));
execFileSync(path.join(process.env.SystemRoot, 'System32/tar.exe'), ['-a', '-c', '-f', zip, '-C', tmp, 'MorphDrum']);
fs.rmSync(tmp, { recursive: true });
console.log('MorphDrum-Windows.zip', (fs.statSync(zip).size / 1048576).toFixed(1) + ' MB');
