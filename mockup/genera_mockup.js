// genera_mockup.js - puts the scripts of MorphDrum for Max (window and engine) into template.html. Usage: node genera_mockup.js
const fs = require('fs'), path = require('path'), MD = path.resolve(__dirname, '../../../Max/cex_max_device/MorphDrum');
const js = f => JSON.stringify(fs.readFileSync(path.join(MD, f), 'utf8')).replace(/<\//g, '<\\/');
let s = fs.readFileSync(path.join(__dirname, 'template.html'), 'utf8');
s = s.replace('/*VIEW*/0', () => js('md_view.js')).replace('/*ENGINE*/0', () => js('md_engine.js'));
fs.writeFileSync(path.join(__dirname, 'MorphDrum_standalone_ui.html'), s);
console.log('MorphDrum_standalone_ui.html', s.length);
