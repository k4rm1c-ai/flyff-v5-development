// Plain-language grouped-resource help. The API still enforces all draft gates.
(function () {
  const make = (tag, value, className) => {
    const element = document.createElement(tag);
    element.textContent = String(value ?? '');
    if (className) element.className = className;
    return element;
  };

  window.renderGroupedGuidance = data => {
    const panel = document.getElementById('groupedGuide');
    const help = data.help;
    if (!panel || !help) return;
    panel.replaceChildren(
      make('h2', help.title),
      make('p', help.purpose),
      make('p', help.next_step, 'muted'),
      make('p', help.example.record
        ? `Example: ${help.example.record} · ${help.example.field} — ${help.example.note}`
        : 'No matching record. Search another name or ID.', 'chip')
    );
    const rows = [...document.querySelectorAll('#records > li.record')].slice(-data.records.length);
    for (let index = 0; index < rows.length; index += 1) {
      const record = data.records[index];
      const row = rows[index];
      if (!record || !row) continue;
      if (!row.querySelector('details.record-help')) {
        const details = make('details', '', 'record-help');
        details.append(make('summary', 'What can I change?'));
        details.append(make('p', record.guide || help.next_step));
        const fields = help.fields_by_file?.[record.source_file] || {};
        const current = record.fields || {};
        for (const [name, value] of Object.entries(current).slice(0, 12)) {
          const known = fields[name] || fields[name.split('@')[0]];
          const meaning = known?.meaning || 'Meaning has not been verified; keep this value unchanged.';
          details.append(make('p', `${known?.label || name}: ${meaning} Current value: ${String(value).slice(0, 80)}`, 'chip'));
        }
        row.append(details);
      }
      if (['items', 'movers'].includes(data.domain) && record.source_file && record.id) {
        const params = new URLSearchParams({studio_file: record.source_file,
          studio_side: data.side, studio_key: record.id});
        const link = make('a', 'Open named fields in the editor', 'edit-link');
        link.href = '/?' + params;
        row.append(link);
      }
    }
  };
}());
