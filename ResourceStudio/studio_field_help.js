/* Guidance for the existing lossless record editors. No source data is modified here. */
const studioGuides = {
  'propItemEtc.inc': {purpose:'Piercing availability and card bonuses', sample:'Choose a piercing item or bonus row, then inspect its item ID and bonus tokens.', fields:{dwID:'Item define used by the piercing rule.'}},
  'propMoverEx.inc': {purpose:'Mover behavior calls', sample:'Find a mover name, then inspect one recognized call argument.', fields:{}},
  'propDropEvent.inc': {purpose:'Event drop calls', sample:'Find a DropItem row and inspect the item and quantity arguments.', fields:{}},
  'propKarma.txt': {purpose:'Karma grade rules', sample:'Select a grade row; compare each named column with the source header.', fields:{}},
  'propMotion.txt': {purpose:'Motion definitions', sample:'Select a motion ID; compare its named columns with the source header.', fields:{}},
  'propTroupeSkill.txt': {purpose:'Party skill definitions', sample:'Select a party skill ID; compare its named columns with the source header.', fields:{}},
  'Constant.inc': {purpose:'Language and mode rate settings', sample:'Select a language/mode/setting row, then edit its multiplier.', fields:{setting:'Name of the rate setting.',multiplier:'Numeric rate multiplier read by the project loader.'}},
  'expTable.inc': {purpose:'Experience and progression tables', sample:'Find a characterized section and inspect one level row.', fields:{experience:'Experience threshold in the characterized section.',pxp:'PXP amount in the characterized section.',gp:'GP amount in the characterized section.',limit_experience:'Experience limit in the characterized section.',value:'Value in a characterized table section.'}},
  'jobItem.inc': {purpose:'Starting items by job and character type', sample:'Select a job and inspect its item ID, item type, and quantity.', fields:{item_id:'Item define; cross-check defineItem.h and propItem.txt.',item_type:'Item type token used by the job grant loader.',quantity:'Number granted by this row.'}},
  'etc.inc': {purpose:'Localized display names', sample:'Select a symbol and edit one language string.', fields:{korean:'Korean display string.',english:'English display string.',japanese:'Japanese display string.',chinese:'Chinese display string.',thai:'Thai display string.',taiwanese:'Taiwanese display string.'}}
};
function studioFieldGuide(path, field, record) {
  const guide = studioGuides[path] || {purpose:'Resource record',sample:'Review the source row before editing.',fields:{}};
  const name = field.label || field.name;
  const unknown = /^column_|^token_/.test(name);
  const meaning = guide.fields[name] || (unknown ? 'Meaning has not been verified from the loader; this value remains read only.' : 'Source column name. Check the owning loader and nearby rows before changing it.');
  const example = record.fields.find(f => (f.label || f.name) === name)?.value || '—';
  document.querySelector('#fieldHelp').innerHTML = '<h3>'+escape(name)+'</h3><p>'+escape(guide.purpose)+'</p><p>'+escape(meaning)+'</p><p>Current example: <code>'+escape(example)+'</code></p><p>'+escape(guide.sample)+'</p>';
}
function studioAttachHelp(path, record, selector) {
  const guide = studioGuides[path];
  if (!guide) return;
  document.querySelector('#fieldHelp').innerHTML = '<h3>'+escape(guide.purpose)+'</h3><p>'+escape(guide.sample)+'</p><p>Select a field to see its meaning and current example.</p>';
  document.querySelectorAll(selector).forEach(input => {
    const index = Number(input.dataset.sixIndex ?? input.dataset.fourIndex);
    input.addEventListener('focus', () => studioFieldGuide(path, record.fields[index], record));
  });
}
const studioOriginalSixRecord = openSixRecord;
openSixRecord = async function(line) { await studioOriginalSixRecord(line); if (window.sixRecord?.line === line) studioAttachHelp(window.sixState.path, window.sixRecord, '#fields input[data-six-index]'); };
const studioOriginalFourRecord = openFourRecord;
openFourRecord = async function(key) { await studioOriginalFourRecord(key); if (window.fourRecord?.key === key) studioAttachHelp(window.fourState.path, window.fourRecord, '#fields input[data-four-index]'); };
function studioReview(record, inputs, indexKey) {
  const changes = record.fields.map((field, index) => ({field, index, input:document.querySelector(inputs+'['+indexKey+'="'+(field.index ?? index)+'"]')}))
    .filter(row => row.field.editable && row.input && row.input.value !== row.field.value);
  if (changes.length !== 1) return true; // Existing validation explains this case.
  const row = changes[0], name = row.field.label || row.field.name;
  return window.confirm('Review isolated draft\n\nResource: '+record.table+'\nRecord: '+(record.key || record.id)+'\nField: '+name+'\nBefore: '+row.field.value+'\nAfter: '+row.input.value+'\n\nSave this one-field draft outside the running game?');
}
const studioOriginalSaveSix = saveSix;
saveSix = async function() { if (studioReview(window.sixRecord, '#fields input', 'data-six-index')) await studioOriginalSaveSix(); };
const studioOriginalSaveFour = saveFour;
saveFour = async function() { if (studioReview(window.fourRecord, '#fields input', 'data-four-index')) await studioOriginalSaveFour(); };

// Open a named Original record selected in Grouped Resources. All edits still use
// the existing source-hash-checked, isolated draft routes.
window.studioOpenDeepLink = async function() {
  const query = new URLSearchParams(location.search);
  const file = query.get('studio_file'), side = query.get('studio_side') || 'client';
  if (!file || !['client','server'].includes(side)) return;
  document.querySelector('#sourceChoice').value = 'runtime';
  document.querySelector('#babyBrowser').style.display = 'none';
  document.querySelector('#runtimeBrowser').style.display = 'block';
  document.querySelector('#runtimeSide').value = side;
  document.querySelector('#runtimeSearch').value = file;
  await loadRuntime();
  if (typeof fourNames !== 'undefined' && fourNames.has(file) && query.has('studio_key')) {
    await openFour(side, file);
    await openFourRecord(query.get('studio_key'));
  } else if (typeof sixNames !== 'undefined' && sixNames.has(file) && query.has('studio_line')) {
    const line = Number(query.get('studio_line'));
    if (!Number.isSafeInteger(line) || line < 1) return;
    await openSix(side, file);
    await openSixRecord(line);
  } else if (['propItem.txt', 'propMover.txt'].includes(file) && query.has('studio_key')) {
    await selectRuntime(side, file);
    await selectCurrentRecord(query.get('studio_key'));
  }
};
