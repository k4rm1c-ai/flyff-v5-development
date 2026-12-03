/* Named, paired NPC shop drafts. The game resources remain read only. */
(() => {
  let guideRequest;
  function guide() {
    if (!guideRequest) guideRequest = fetch('/api/grouped-npc-shop-fields', {cache: 'no-store'})
      .then(response => response.json()).then(data => data.fields);
    return guideRequest;
  }
  function node(tag, value, className) {
    const element = document.createElement(tag);
    element.textContent = value;
    if (className) element.className = className;
    return element;
  }
  window.renderNpcShopEditor = (parent, record) => {
    if (!record.fields || !record.source_file || !record.id || !record.npc) return;
    const panel = node('details', '', 'record-help');
    panel.append(node('summary', 'Edit this NPC shop row'));
    const body = node('div', '', 'grid');
    panel.append(body);
    parent.append(panel);
    panel.addEventListener('toggle', async () => {
      if (!panel.open || body.childElementCount) return;
      try {
        const fields = (await guide()).filter(field => field.editable);
        const label = node('label', 'Field');
        const select = document.createElement('select');
        select.setAttribute('aria-label', 'NPC shop field');
        for (const field of fields) {
          const option = document.createElement('option');
          option.value = field.field;
          option.textContent = field.label;
          select.append(option);
        }
        const input = document.createElement('input');
        input.setAttribute('aria-label', 'New shop field value');
        input.maxLength = 80;
        const help = node('p', '', 'muted');
        const readonly = node('p', `Stored legacy total: ${record.fields.total_number}. The current shop generator does not use it.`, 'muted');
        const save = node('button', 'Save paired review draft');
        const status = node('span', '', 'muted');
        function choose() {
          const field = fields.find(row => row.field === select.value);
          input.value = record.fields[field.field];
          help.textContent = `${field.help} Example: ${field.example}`;
        }
        select.addEventListener('change', choose);
        choose();
        save.addEventListener('click', async () => {
          save.disabled = true;
          try {
            const response = await fetch('/api/grouped-npc-shop-draft', {
              method: 'POST', headers: {'Content-Type': 'application/json', 'X-Studio-Profile': 'original'},
              body: JSON.stringify({source_file: record.source_file, id: record.id,
                                    field: select.value, value: input.value})
            });
            const data = await response.json();
            if (!response.ok) throw Error(data.error || 'Draft failed');
            status.textContent = `Review draft saved outside the game: ${data.before} → ${data.after}`;
          } catch (error) {
            status.textContent = error.message;
          } finally {
            save.disabled = false;
          }
        });
        label.append(select);
        body.append(label, input, help, readonly, save, status);
      } catch (error) {
        body.append(node('p', error.message, 'warn'));
      }
    });
  };
})();
