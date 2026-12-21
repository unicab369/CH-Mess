let columns = [
  '#', 'Part No.', 'Freq', 'SRAM', 'Flash', 'VDD MIN', 'VDD MAX', 'GPIO',
  'SPI', 'IIC', 'UART', 'RTC', 'IIS', 'CAN', 'USB2.0', 'Features', 'Package'
];

const head = document.querySelector('#table-head');
const body = document.querySelector('#table-body');
const search = document.querySelector('#search');
const packageFilter = document.querySelector('#package-filter');
const resultCount = document.querySelector('#result-count');
const table = document.querySelector('table');
const columnPicker = document.querySelector('#column-picker');
const columnMenu = document.querySelector('#column-menu');
const familyButtons = document.querySelectorAll('[data-dataset]');
const catalog = document.querySelector('.catalog');
const blockView = document.querySelector('#block-view');
const blockDiagram = document.querySelector('#block-diagram');

const datasets = {
  CH32V: '#embedded-ch32v-csv',
  CH32X: '#embedded-ch32x-csv',
  CH32L: '#embedded-ch32l-csv',
  CH5xx: '#embedded-ch5xx-csv',
  Price: '#embedded-price-csv'
};

let chips = [];
const validDatasets = new Set(['CH32V', 'CH32X', 'CH32L', 'CH5xx', 'Price', 'Block']);
const initialDataset = new URLSearchParams(window.location.search).get('family');
let activeDataset = validDatasets.has(initialDataset) ? initialDataset : 'CH32V';
let sortColumn = activeDataset === 'Price' ? 2 : null;
let sortDirection = 1;
const defaultVisibleColumns = new Set([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 16]);
const visibleColumns = new Set(defaultVisibleColumns);
const columnWidths = [38, 82, 100, 52, 80, 62, 62, 56, 42, 42, 42, 42, 54, 54, 96, 72, 100];

function parseCSV(text) {
  const rows = [];
  let row = [];
  let field = '';
  let quoted = false;

  for (let i = 0; i < text.length; i += 1) {
    const char = text[i];
    if (quoted) {
      if (char === '"' && text[i + 1] === '"') { field += '"'; i += 1; }
      else if (char === '"') quoted = false;
      else field += char;
    } else if (char === '"') quoted = true;
    else if (char === ',') { row.push(field.trim()); field = ''; }
    else if (char === '\n' || char === '\r') {
      if (char === '\r' && text[i + 1] === '\n') i += 1;
      row.push(field.trim()); field = '';
      if (row.some((cell) => cell !== '')) rows.push(row);
      row = [];
    } else field += char;
  }
  if (field.length || row.length) { row.push(field.trim()); if (row.some((cell) => cell !== '')) rows.push(row); }
  return rows;
}

function renderHeader() {
  head.innerHTML = '';
  columns.forEach((column, index) => {
    const th = document.createElement('th');
    th.scope = 'col';
    th.dataset.column = index;
    const button = document.createElement('button');
    button.type = 'button';
    button.innerHTML = `${column}<span class="sort-mark" aria-hidden="true">↕</span>`;
    button.addEventListener('click', () => {
      if (sortColumn === index) sortDirection *= -1;
      else { sortColumn = index; sortDirection = 1; }
      render();
    });
    th.append(button);
    head.append(th);
  });
}

function buildColumnPicker() {
  columnMenu.replaceChildren();
  const selectAllLabel = document.createElement('label');
  const selectAll = document.createElement('input');
  selectAll.type = 'checkbox';
  selectAll.checked = visibleColumns.size === columns.length;
  selectAllLabel.append(selectAll, document.createTextNode('Select all'));
  columnMenu.append(selectAllLabel);
  const defaultButton = document.createElement('button');
  defaultButton.type = 'button';
  defaultButton.className = 'menu-action';
  defaultButton.textContent = 'Default';
  defaultButton.addEventListener('click', () => {
    visibleColumns.clear();
    defaultVisibleColumns.forEach((index) => visibleColumns.add(index));
    columnMenu.querySelectorAll('input[data-column]').forEach((checkbox) => {
      checkbox.checked = visibleColumns.has(Number(checkbox.dataset.column));
    });
    updateSelectAll();
    applyColumnVisibility();
  });
  columnMenu.append(defaultButton);
  const divider = document.createElement('div');
  divider.className = 'menu-divider';
  columnMenu.append(divider);

  columns.forEach((column, index) => {
    if (index < 2) return;
    const label = document.createElement('label');
    const checkbox = document.createElement('input');
    checkbox.type = 'checkbox';
    checkbox.dataset.column = index;
    checkbox.checked = visibleColumns.has(index);
    label.append(checkbox, document.createTextNode(column));
    columnMenu.append(label);
  });

  selectAll.addEventListener('change', () => {
    visibleColumns.clear();
    (selectAll.checked ? columns.map((_, index) => index) : [...defaultVisibleColumns])
      .forEach((index) => visibleColumns.add(index));
    columnMenu.querySelectorAll('input[data-column]').forEach((checkbox) => {
      checkbox.checked = visibleColumns.has(Number(checkbox.dataset.column));
    });
    updateSelectAll();
    applyColumnVisibility();
  });

  columnMenu.querySelectorAll('input[data-column]').forEach((checkbox) => {
    checkbox.addEventListener('change', () => {
      const index = Number(checkbox.dataset.column);
      if (checkbox.checked) visibleColumns.add(index);
      else visibleColumns.delete(index);
      updateSelectAll();
      applyColumnVisibility();
    });
  });

  function updateSelectAll() {
    const allSelected = columns.slice(2).every((_, offset) => visibleColumns.has(offset + 2));
    const noneSelected = columns.slice(2).every((_, offset) => !visibleColumns.has(offset + 2));
    selectAll.checked = allSelected;
    selectAll.indeterminate = !allSelected && !noneSelected;
  }
}

function applyColumnVisibility() {
  const widths = activeDataset === 'Price'
    ? [38, 90, 102, 102, 100, 70, 78, 90, 60, 90]
    : columnWidths;
  const visibleWidth = columns.reduce((total, _, index) => total + (visibleColumns.has(index) ? widths[index] : 0), 0);
  table.style.width = `${visibleWidth}px`;
  document.querySelectorAll('thead th').forEach((cell, index) => {
    cell.hidden = !visibleColumns.has(index);
    cell.style.width = `${widths[index]}px`;
  });
  body.querySelectorAll('tr').forEach((row) => {
    row.querySelectorAll('td').forEach((cell, index) => {
      cell.hidden = !visibleColumns.has(index);
    });
  });
}

function render() {
  const query = search.value.trim().toLowerCase();
  const selectedPackage = packageFilter.value;
  const filtered = chips.filter((chip) => {
    const matchesText = chip.some((value) => value.toLowerCase().includes(query));
    const matchesPackage = !selectedPackage || chip[16] === selectedPackage;
    return matchesText && matchesPackage;
  });

  if (sortColumn !== null) filtered.sort((a, b) => {
    const left = a[sortColumn] || '';
    const right = b[sortColumn] || '';
    const priceSort = activeDataset === 'Price' && sortColumn === 2;
    const leftNumber = priceSort
      ? Number.parseFloat(left.match(/\d+(?:\.\d+)?/)?.[0])
      : Number.parseFloat(left.replace(/[^\d.]/g, ''));
    const rightNumber = priceSort
      ? Number.parseFloat(right.match(/\d+(?:\.\d+)?/)?.[0])
      : Number.parseFloat(right.replace(/[^\d.]/g, ''));
    const comparison = Number.isNaN(leftNumber) || Number.isNaN(rightNumber)
      ? left.localeCompare(right, undefined, { numeric: true, sensitivity: 'base' })
      : leftNumber - rightNumber;
    return comparison * sortDirection;
  });

  body.replaceChildren();
  if (!filtered.length) {
    const row = document.createElement('tr');
    const cell = document.createElement('td');
    cell.className = 'message';
    cell.colSpan = columns.length;
    cell.textContent = 'No chips match that search.';
    row.append(cell);
    body.append(row);
  } else {
    const fragment = document.createDocumentFragment();
    filtered.forEach((chip, rowIndex) => {
      const row = document.createElement('tr');
      chip.forEach((value, index) => {
        const cell = document.createElement('td');
        if (activeDataset === 'Price' && ['Link', 'Datasheet'].includes(columns[index]) && value.trim()) {
          try {
            const url = new URL(value.trim());
            if (url.protocol === 'http:' || url.protocol === 'https:') {
              const link = document.createElement('a');
              link.href = url.href;
              link.textContent = 'link';
              cell.append(link);
            } else cell.textContent = value;
          } catch {
            cell.textContent = value;
          }
        } else cell.textContent = index === 0 ? String(rowIndex + 1) : value;
        if (index === 0) cell.className = 'chip-id';
        if (columns[index] === 'Part No.' && value.includes('*')) cell.classList.add('part-no-asterisk');
        row.append(cell);
      });
      fragment.append(row);
    });
    body.append(fragment);
  }

  resultCount.textContent = `${filtered.length} of ${chips.length} chips`;
  head.querySelectorAll('th').forEach((th, index) => {
    const active = index === sortColumn;
    th.setAttribute('aria-sort', active ? (sortDirection === 1 ? 'ascending' : 'descending') : 'none');
    th.querySelector('.sort-mark').textContent = active ? (sortDirection === 1 ? '↑' : '↓') : '↕';
  });
  applyColumnVisibility();
}

function showError(message) {
  resultCount.textContent = 'Could not load chip data';
  body.innerHTML = '';
  const row = document.createElement('tr');
  const cell = document.createElement('td');
  cell.className = 'message';
  cell.colSpan = columns.length;
  cell.textContent = message;
  row.append(cell);
  body.append(row);
}

async function loadChips(datasetName = activeDataset) {
  try {
    const isPrice = datasetName === 'Price';
    columns = isPrice
      ? ['#', 'Part No.', 'Price', 'Price 2', 'Freq', 'SRAM', 'Flash', 'Package', 'Link', 'Datasheet']
      : ['#', 'Part No.', 'Freq', 'SRAM', 'Flash', 'VDD MIN', 'VDD MAX', 'GPIO', 'SPI', 'IIC', 'UART', 'RTC', 'IIS', 'CAN', 'USB2.0', 'Features', 'Package'];
    visibleColumns.clear();
    (isPrice ? columns.map((_, index) => index) : defaultVisibleColumns).forEach((index) => visibleColumns.add(index));
    packageFilter.closest('.filter-wrap').hidden = isPrice;
    columnPicker.hidden = isPrice;
    document.querySelector('.catalog').classList.toggle('price-view', isPrice);
    document.querySelector('.catalog').setAttribute('aria-label', isPrice ? 'Chip prices' : 'CH32 chip table');
    const csvText = document.querySelector(datasets[datasetName])?.textContent;
    if (!csvText?.trim()) throw new Error(`Embedded ${datasetName} data is missing.`);
    const records = parseCSV(csvText);
    const header = records.shift();
    if (!header || header.length !== columns.length) throw new Error(`The ${datasetName} data should contain ${columns.length} columns.`);
    chips = records
      .filter((record) => isPrice ? record.length <= columns.length : record.length === columns.length)
      .map((record) => {
        const normalized = [...record, ...Array(Math.max(0, columns.length - record.length)).fill('')];
        return ['', ...normalized.slice(1)];
      });
    if (!chips.length) throw new Error(`The ${datasetName} CSV does not contain any chip rows.`);

    packageFilter.replaceChildren(new Option('All packages', ''));
    [...new Set(chips.map((chip) => chip[16]).filter(Boolean))].sort().forEach((item) => {
      const option = document.createElement('option');
      option.value = item;
      option.textContent = item.replaceAll('_', ' ');
      packageFilter.append(option);
    });
    renderHeader();
    buildColumnPicker();
    render();
  } catch (error) {
    showError(`${error.message} Run a local web server or open the bundled HTML file.`);
  }
}

function readBlockData() {
  const text = document.querySelector('#embedded-block-data')?.textContent || '';
  return text.split(/\r?\n/).map((line) => line.trim()).filter(Boolean).map((line) => {
    const segments = line.split(';').map((segment) => segment.trim());
    const headerParts = (segments.shift() || '').split(',').map((item) => item.trim()).filter(Boolean);
    const sections = segments.filter(Boolean).map((segment) => {
      const isRow = segment.startsWith('#r:');
      const content = isRow ? segment.slice(3).trim() : segment;
      return {
        type: isRow ? 'row' : 'column',
        items: isRow
          ? (content ? [content] : [])
          : content.split(',').map((item) => item.trim()).filter(Boolean)
      };
    });
    return { name: headerParts[0], headerParts, sections };
  }).filter((chip) => chip.name && chip.sections.length);
}

const blockChips = readBlockData();

function renderBlockDiagram() {
  blockDiagram.replaceChildren();
  if (!blockChips.length) {
    const message = document.createElement('p');
    message.className = 'block-empty';
    message.textContent = 'No block diagram data is available yet.';
    blockDiagram.append(message);
    return;
  }

  blockChips.forEach((chip) => {
    const block = document.createElement('article');
    block.className = 'chip-system-block';
    const header = document.createElement('h2');
    header.className = 'chip-system-name';
    header.style.gridTemplateColumns = `repeat(${chip.headerParts.length}, minmax(0, 1fr))`;
    chip.headerParts.forEach((item) => {
      const cell = document.createElement('span');
      cell.textContent = item;
      header.append(cell);
    });
    block.append(header);

    let columnRun = [];
    let columnIndex = 0;
    const flushColumns = () => {
      if (!columnRun.length) return;
      const columns = document.createElement('div');
      columns.className = 'chip-system-columns';
      columns.style.gridTemplateColumns = `repeat(${columnRun.length}, minmax(110px, 1fr))`;
      columnRun.forEach((items) => {
        columnIndex += 1;
        const column = document.createElement('section');
        column.className = `block-group block-group-${columnIndex}`;
        const list = document.createElement('ul');
        items.forEach((item) => {
          const entry = document.createElement('li');
          entry.textContent = item;
          list.append(entry);
        });
        column.append(list);
        columns.append(column);
      });
      block.append(columns);
      columnRun = [];
    };

    chip.sections.forEach((section) => {
      if (section.type === 'column') {
        columnRun.push(section.items);
        return;
      }
      flushColumns();
      const row = document.createElement('div');
      row.className = 'block-data-row';
      row.style.gridTemplateColumns = `repeat(${section.items.length}, minmax(0, 1fr))`;
      section.items.forEach((item) => {
        const cell = document.createElement('span');
        cell.textContent = item;
        row.append(cell);
      });
      block.append(row);
    });
    flushColumns();
    blockDiagram.append(block);
  });
}

function showDataset(datasetName) {
  const isBlock = datasetName === 'Block';
  catalog.hidden = isBlock;
  blockView.hidden = !isBlock;
  if (isBlock) renderBlockDiagram();
}

function switchDataset(datasetName, updateUrl = true) {
  if (!validDatasets.has(datasetName)) return;
  if (datasetName === activeDataset) {
    const currentFamily = new URLSearchParams(window.location.search).get('family');
    if (updateUrl && currentFamily !== datasetName) {
      const url = new URL(window.location.href);
      url.searchParams.set('family', datasetName);
      window.history.pushState({ family: datasetName }, '', url);
    }
    return;
  }
  activeDataset = datasetName;
  familyButtons.forEach((button) => {
    const active = button.dataset.dataset === datasetName;
    button.classList.toggle('active', active);
    button.setAttribute('aria-selected', String(active));
  });
  showDataset(datasetName);
  if (datasetName !== 'Block') {
    search.value = '';
    packageFilter.value = '';
    sortColumn = datasetName === 'Price' ? 2 : null;
    sortDirection = 1;
    loadChips(datasetName);
  }

  if (updateUrl) {
    const url = new URL(window.location.href);
    url.searchParams.set('family', datasetName);
    window.history.pushState({ family: datasetName }, '', url);
  }
}

search.addEventListener('input', render);
packageFilter.addEventListener('change', render);
familyButtons.forEach((button) => button.addEventListener('click', () => switchDataset(button.dataset.dataset)));
window.addEventListener('popstate', () => {
  const family = new URLSearchParams(window.location.search).get('family');
  switchDataset(validDatasets.has(family) ? family : 'CH32V', false);
});
document.addEventListener('keydown', (event) => {
  if (event.key === '/' && !['INPUT', 'TEXTAREA', 'SELECT'].includes(document.activeElement.tagName)) {
    event.preventDefault();
    search.focus();
  }
  if (event.key === 'Escape' && document.activeElement === search) {
    search.value = '';
    render();
    search.blur();
  }
  if (event.key === 'Escape') columnPicker.open = false;
});
document.addEventListener('click', (event) => {
  if (columnPicker.open && !columnPicker.contains(event.target)) columnPicker.open = false;
});

familyButtons.forEach((button) => {
  const active = button.dataset.dataset === activeDataset;
  button.classList.toggle('active', active);
  button.setAttribute('aria-selected', String(active));
});
showDataset(activeDataset);
if (activeDataset === 'Block') renderBlockDiagram();
else loadChips(activeDataset);
