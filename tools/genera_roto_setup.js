// Writes scripts/roto_setup.json, the setup of the Roto-Control to import in ROTO-SETUP (File > Import), from the tables of src/roto.js.
// Usage: node tools/genera_roto_setup.js
'use strict';
const fs = require('fs'), path = require('path'), ROOT = path.resolve(__dirname, '..');
const T = new Function('N', 'eng', fs.readFileSync(path.join(ROOT, 'src/roto.js'), 'utf8') + '\nreturn { ROTO_PAGES, ROTO_CH, ROTO_KNOB, ROTO_BTN, ROTO_CENTRE };')();
const VOICES = /^const NAMES = (\[.*?\]);/m.exec(fs.readFileSync(path.join(ROOT, 'scripts/md_engine.js'), 'utf8')), names = JSON.parse(VOICES[1]);
const none = new Array(16).fill(''), knobs = [], buttons = [];
T.ROTO_PAGES.forEach((page, p) => page.forEach((n, k) => {
	const controlIndex = p * 8 + k, controlChannel = T.ROTO_CH[p], common = { controlIndex, controlMode: 0, controlChannel, minValue: 0, maxValue: 127 };
	knobs.push({ ...common, controlParam: T.ROTO_KNOB + k, nrpnAddress: 0, controlName: n, colorScheme: 1, hapticMode: 0, hapticIndent1: T.ROTO_CENTRE.includes(n) ? 64 : 255, hapticIndent2: 255, hapticSteps: 0, stepNames: none });
	buttons.push({ ...common, controlParam: T.ROTO_BTN + k, nrpnAddress: 65535, controlName: names[k], colorScheme: 1, ledOnColor: 14, ledOffColor: 70, hapticMode: 0, hapticSteps: 0, stepNames: none });
}));
fs.writeFileSync(path.join(ROOT, 'scripts/roto_setup.json'), JSON.stringify({ version: 1, type: 'MIDI', name: 'MORPHDRUM', index: 1, knobs, buttons }, null, '\t') + '\n');
console.log('scripts/roto_setup.json', knobs.length + ' knobs, ' + buttons.length + ' buttons');
