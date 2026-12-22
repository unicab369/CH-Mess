let columns = [
  '#', 'Part No.', 'Freq', 'SRAM', 'Flash', 'VMIN', 'VMAX', 'GPIO',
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
const diagramView = document.querySelector('#diagram-view');
const chipPartSelect = document.querySelector('#chip-part-select');
const packageSelect = document.querySelector('#package-select');
const pinoutDiagram = document.querySelector('#pinout-diagram');

const datasets = {
  CH32V00x: '#embedded-ch32v-csv',
  CH32Vxx: '#embedded-ch32v-csv',
  'CH32X/L': ['#embedded-ch32x-csv', '#embedded-ch32l-csv'],
  CH5xx: '#embedded-ch5xx-csv',
  Price: '#embedded-price-csv'
};

let chips = [];
const validDatasets = new Set(['CH32V00x', 'CH32Vxx', 'CH32X/L', 'CH5xx', 'Price', 'Block', 'Diagram']);
const initialDataset = new URLSearchParams(window.location.search).get('family');
let activeDataset = validDatasets.has(initialDataset) ? initialDataset : 'CH32V00x';
let sortColumn = activeDataset === 'Price' ? 2 : null;
let sortDirection = 1;
const visibleColumns = new Set(columns.map((_, index) => index));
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
    columns.forEach((_, index) => visibleColumns.add(index));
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
    if (selectAll.checked) columns.forEach((_, index) => visibleColumns.add(index));
    else {
      visibleColumns.add(0);
      visibleColumns.add(1);
    }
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
    : activeDataset !== 'Block' && activeDataset !== 'Diagram'
      ? [...columnWidths, 100]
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
    const packageSort = columns[sortColumn] === 'Package';
    const leftNumber = priceSort
      ? Number.parseFloat(left.match(/\d+(?:\.\d+)?/)?.[0])
      : Number.parseFloat(left.replace(/[^\d.]/g, ''));
    const rightNumber = priceSort
      ? Number.parseFloat(right.match(/\d+(?:\.\d+)?/)?.[0])
      : Number.parseFloat(right.replace(/[^\d.]/g, ''));
    const comparison = packageSort || Number.isNaN(leftNumber) || Number.isNaN(rightNumber)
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
        const linkColumn = (activeDataset === 'Price' && columns[index] === 'LCSC') || columns[index] === 'Datasheet';
        if (linkColumn && value.trim()) {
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
      ? ['#', 'Part No.', 'Price', 'Price 2', 'Freq', 'SRAM', 'Flash', 'Package', 'LCSC', 'Datasheet']
      : ['#', 'Part No.', 'Freq', 'SRAM', 'Flash', 'VMIN', 'VMAX', 'GPIO', 'SPI', 'IIC', 'UART', 'RTC', 'IIS', 'CAN', 'USB2.0', 'Features', 'Package', 'Datasheet'];
    visibleColumns.clear();
    columns.forEach((_, index) => visibleColumns.add(index));
    packageFilter.closest('.filter-wrap').hidden = isPrice;
    columnPicker.hidden = isPrice;
    document.querySelector('.catalog').classList.toggle('price-view', isPrice);
    document.querySelector('.catalog').setAttribute('aria-label', isPrice ? 'Chip prices' : 'CH32 chip table');
    const dataSelectors = Array.isArray(datasets[datasetName]) ? datasets[datasetName] : [datasets[datasetName]];
    const records = dataSelectors.flatMap((selector) => {
      const csvText = document.querySelector(selector)?.textContent;
      if (!csvText?.trim()) throw new Error(`Embedded ${datasetName} data is missing.`);
      const datasetRecords = parseCSV(csvText);
      const header = datasetRecords.shift();
      const expectedHeaderColumns = columns.length;
      if (!header || header.length !== expectedHeaderColumns) throw new Error(`The ${datasetName} data should contain ${expectedHeaderColumns} columns.`);
      return datasetRecords;
    }).filter((record) => {
      const isV00xPart = /^V00[2-7](?:\s|$)/i.test(record[0] || '');
      if (datasetName === 'CH32V00x') return isV00xPart;
      if (datasetName === 'CH32Vxx') return !isV00xPart;
      return true;
    });
    const expectedRecordColumns = columns.length - 1;
    chips = records
      .map((record) => record[0] === '' ? record.slice(1) : record)
      .filter((record) => isPrice ? record.length <= expectedRecordColumns : record.length === expectedRecordColumns)
      .map((record) => ['', ...record, ...Array(Math.max(0, columns.length - 1 - record.length)).fill('')]);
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

const pinColorCodes = {
  analog: '#e9c46a',
  timer: '#5db7b0',
  spi: '#c084fc',
  i2c: '#7b9cff',
  uart: '#f4a261',
  aurt: '#f4a261',
  other: '#aeb4b9',
  vdd: '#fa1717',
  vss: '#8a5b3d'
};

function resolvePinColor(color) {
  if (!color) return '';
  return color.startsWith('#') ? color : (pinColorCodes[color.toLowerCase()] || pinColorCodes.other);
}

function pinLabelTextColor(backgroundColor, fallback) {
  const resolvedColor = resolvePinColor(backgroundColor);
  if (!resolvedColor) return fallback;
  let hex = resolvedColor.slice(1);
  if (hex.length === 3 || hex.length === 4) hex = [...hex.slice(0, 3)].map((part) => part + part).join('');
  if (hex.length < 6) return fallback;
  const red = parseInt(hex.slice(0, 2), 16);
  const green = parseInt(hex.slice(2, 4), 16);
  const blue = parseInt(hex.slice(4, 6), 16);
  return (red * 299 + green * 587 + blue * 114) / 1000 < 145 ? '#fff' : '#101719';
}

function readPinoutData() {
  const data = document.getElementById('embedded-pinout-data');
  if (!data) return [];
  return JSON.parse(data.textContent).map((part) => ({
    id: `${part.partNumber}:${part.packageId}`,
    name: part.family,
    partNumber: part.partNumber,
    packageName: part.packageId,
    pins: part.pins.map((pin) => ({
      ...pin,
      numberColor: pin.numberColor || '',
      labels: pin.labels.map((label) => ({ text: label.text, color: label.color || '' }))
    }))
  })).filter((part) => part.name && part.pins.length);
}

const pinoutChips = readPinoutData();
const chipPartOrder = [
  'CH32V002/4', 'CH32V003', 'CH32V005/6', 'CH32x007', 'CH32x103',
  'CH32V203', 'CH32V208', 'CH32x4xx', 'CH570/2', 'CH582/3', 'CH584/5', 'CH591/2'
];
const chipPartOptions = [...new Set(pinoutChips.map((chip) => chip.name))]
  .sort((a, b) => chipPartOrder.indexOf(a) - chipPartOrder.indexOf(b))
  .map((name) => new Option(name, name));
const packageTemplates = [
  ['SOP-16', 16],
  ['TSSOP-16', 16],
  ['TSSOP-20', 20],
  ['QSOP-24', 24],
  ['QSOP-28', 28],
  ['DFN-10X3', 10],
  ['QFN-12', 12],
  ['QFN-20', 20],
  ['QFN-28', 28],
  ['QFN-32', 32],
  ['QFN-48', 48],
  ['QFN-48x7', 48],
  ['QFN-68', 68],
  ['LQFP-48', 48],
  ['LQFP-64', 64],
  ['LQFP-64M', 64]
];
chipPartSelect.replaceChildren(...chipPartOptions);
chipPartSelect.value = chipPartOptions[0]?.value || '';
packageSelect.add(new Option('All packages', ''));
const packageNames = new Set([
  ...packageTemplates.map(([name]) => name),
  ...pinoutChips.map((part) => part.packageName)
]);
packageNames.forEach((name) => packageSelect.add(new Option(name, name)));

function makePinElement(pin, side) {
  const row = document.createElement('div');
  row.className = `pinout-pin-${side}`;
  row.style.cssText = 'display:grid;min-width:0;align-items:center;gap:6px';
  const number = document.createElement('span');
  number.style.cssText = 'position:relative;display:flex;width:24px;height:18px;align-items:center;justify-content:center;gap:3px;border:1px solid #53675a;border-radius:0;background:#23312e;color:#c7d0ca;font:500 10px var(--mono)';
  number.textContent = pin.number;
  if (pin.numberColor) number.style.color = resolvePinColor(pin.numberColor);
  if (pin.number === 1) {
    const marker = document.createElement('span');
    marker.className = 'pinout-pin1-marker';
    marker.setAttribute('aria-label', 'Pin 1 indicator');
    number.append(marker);
  }
  const labels = document.createElement('span');
  labels.style.cssText = 'display:grid;min-width:0;gap:1px';
  pin.labels.forEach((label, index) => {
    const text = document.createElement('span');
    text.style.cssText = index === 0
      ? 'overflow-wrap:anywhere;color:#c7d0ca;font:500 10px var(--mono)'
      : 'overflow-wrap:anywhere;color:#c7d0ca;font:9px var(--mono)';
    text.textContent = label.text;
    if (label.color) text.style.color = resolvePinColor(label.color);
    labels.append(text);
  });
  if (side === 'left') row.append(labels, number);
  else if (side === 'right') row.append(number, labels);
  else if (side === 'top') row.append(labels, number);
  else row.append(number, labels);
  return row;
}

function makeInteriorPinCell(pin, showNumber) {
  const cell = document.createElement('span');
  cell.style.cssText = 'min-width:0;padding:2px;overflow-wrap:anywhere';
  if (!pin) return cell;
  if (showNumber) {
    cell.style.cssText = 'position:relative;display:flex;align-items:center;justify-content:center;gap:3px;color:#c7d0ca;font:500 12px var(--mono);text-align:center';
    const number = document.createElement('span');
    number.textContent = pin.number;
    cell.append(number);
    if (pin.number === 1) {
      const marker = document.createElement('span');
      marker.className = 'pinout-pin1-marker';
      marker.setAttribute('aria-label', 'Pin 1 indicator');
      cell.append(marker);
    }
    if (pin.numberColor) cell.style.color = resolvePinColor(pin.numberColor);
    return cell;
  }
  cell.style.cssText = 'color:#c7d0ca;font:500 10px var(--mono);text-align:center';
  const label = pin.labels[0];
  if (label) {
    cell.textContent = label.text;
    if (label.color) cell.style.color = resolvePinColor(label.color);
  }
  return cell;
}

function formatPinoutPartNumber(chip) {
  return chip.partNumber?.replace(/^(CH32[FLMV]\d{3})(?=[A-Z0-9])/, '$1-') || chip.name;
}

function makeAlternatePinLabels(pin, side) {
  const row = document.createElement('div');
  row.className = `pinout-alt-row pinout-alt-row-${side}`;
  const wire = document.createElement('div');
  wire.setAttribute('aria-hidden', 'true');
  wire.style.cssText = 'position:absolute;top:calc(50% - .5px);right:0;left:0;z-index:0;height:0;border-top:1px solid var(--pin-wire)';
  row.append(wire);
  const [primary, ...labels] = pin.labels;
  const primaryParts = primary?.text.split('/') || [];
  const pinName = primaryParts.shift();
  const functions = [
    ...primaryParts.map((text) => ({ text, color: primary.color })),
    ...labels.flatMap((label) => label.text.split('/').map((text) => ({ text, color: label.color })))
  ];
  if (primary) {
    const text = document.createElement('span');
    text.className = 'pinout-pin-name-block';
    text.textContent = pinName;
    text.style.backgroundColor = resolvePinColor(primary.color) || pinColorCodes.other;
    text.style.color = pinLabelTextColor(primary.color, '#101719');
    row.append(text);
  }
  functions.forEach((label) => {
    const text = document.createElement('span');
    text.className = 'pinout-function-block';
    text.textContent = label.text;
    const backgroundColor = resolvePinColor(label.color) || pinColorCodes.other;
    text.style.backgroundColor = backgroundColor;
    text.style.color = pinLabelTextColor(label.color, '#101719');
    row.append(text);
  });
  return row;
}

function makeQfnReferenceDiagram(chip) {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  const setAttrs = (element, attrs) => Object.entries(attrs).forEach(([key, value]) => element.setAttribute(key, value));
  const add = (parent, tag, attrs = {}, text = '') => {
    const element = document.createElementNS('http://www.w3.org/2000/svg', tag);
    setAttrs(element, attrs);
    if (text) element.textContent = text;
    parent.append(element);
    return element;
  };
  const pinCount = Math.max(...chip.pins.map((pin) => pin.number));
  const perSide = pinCount / 4;
  const baseViewHeight = perSide === 17 ? 1178 : perSide === 16 ? 1200 : perSide === 12 ? 1000 : perSide === 8 || perSide === 7 ? 510 : 445;
  const titleY = perSide === 17 ? 35 : perSide === 12 ? 120 : perSide === 16 ? 60 : perSide === 8 ? -80 : perSide === 7 ? -20 : perSide === 5 ? 15 : 55;
  const viewTop = titleY - 30;
  const viewHeight = baseViewHeight - (viewTop - 25);
  const qfnClass = perSide === 17 ? ' pinout-qfn-68' : perSide === 16 ? ' pinout-lqfp64' : perSide === 12 ? ' pinout-qfn-48' : perSide === 8 ? ' pinout-qfn-32 pinout-qfn-large' : perSide === 7 ? ' pinout-qfn-28 pinout-qfn-large' : '';
  setAttrs(svg, { class: `pinout-qfn-reference${qfnClass}`, viewBox: `140 ${viewTop} 1120 ${viewHeight}`, role: 'img', 'aria-label': `${formatPinoutPartNumber(chip)} ${chip.packageName} pinout` });
  add(svg, 'text', { x: 700, y: titleY, class: 'qfn-title' }, formatPinoutPartNumber(chip));

  const cx = 700;
  const cy = perSide === 17 ? 650 : perSide === 16 ? 700 : perSide === 12 ? 600 : perSide === 8 || perSide === 7 ? 300 : 265;
  const bodySide = perSide === 17 ? 470 : perSide === 16 ? 440 : perSide === 12 ? 266 : 180;
  const innerBodySide = perSide === 17 ? 376 : perSide === 16 ? 352 : perSide === 12 ? 216 : 146;
  const radius = bodySide / Math.SQRT2;
  add(svg, 'rect', { x: cx - bodySide / 2, y: cy - bodySide / 2, width: bodySide, height: bodySide, transform: `rotate(45 ${cx} ${cy})`, fill: '#777b7c', stroke: '#101718', 'stroke-width': 3 });
  add(svg, 'rect', { x: cx - innerBodySide / 2, y: cy - innerBodySide / 2, width: innerBodySide, height: innerBodySide, transform: `rotate(45 ${cx} ${cy})`, fill: '#c9cccb', stroke: '#101718', 'stroke-width': 2 });
  add(svg, 'text', { x: cx, y: cy - 12, class: 'qfn-center-title' }, chip.packageName);
  add(svg, 'text', { x: cx, y: cy + 18, class: 'qfn-center-title' }, 'TOP VIEW');

  const pinMap = new Map(chip.pins.map((pin) => [pin.number, pin]));
  if (pinMap.has(0)) {
    const pinZeroName = pinMap.get(0).labels.map((label) => label.text).filter(Boolean).join('/') || 'VSS';
    add(svg, 'text', { x: cx, y: cy + 55, class: 'qfn-badge-text', fill: '#101719' }, `0 · ${pinZeroName}`);
  }
  const centerNote = chip.partNumber === 'CH32V203F8U6'
    ? 'BOOT0=GND'
    : chip.partNumber === 'CH32V203G6U6' ? 'BOOT1=GND'
      : chip.partNumber === 'CH32L103F8U6' ? 'BOOT0=VSS' : '';
  if (centerNote) add(svg, 'text', { x: cx, y: cy + 80, style: 'fill:#222;font:italic 11px var(--mono);text-anchor:middle' }, centerNote);
  const edgePin = (start, end, index, sideCount) => {
    const t = (index + 1) / (sideCount + 1);
    return { x: start.x + (end.x - start.x) * t, y: start.y + (end.y - start.y) * t };
  };
  const corners = {
    top: { x: cx, y: cy - radius },
    right: { x: cx + radius, y: cy },
    bottom: { x: cx, y: cy + radius },
    left: { x: cx - radius, y: cy }
  };
  const groupGeometry = [
    { start: corners.top, end: corners.left, side: 'left', vertex: 'top' },
    { start: corners.left, end: corners.bottom, side: 'left', vertex: 'bottom' },
    { start: corners.top, end: corners.right, side: 'right', vertex: 'top' },
    { start: corners.right, end: corners.bottom, side: 'right', vertex: 'bottom' }
  ];
  const groupSpecs = perSide === 17
    ? [
        { nums: Array.from({ length: 17 }, (_, index) => index + 1), ys: Array.from({ length: 17 }, (_, index) => 78 + index * 33) },
        { nums: Array.from({ length: 17 }, (_, index) => index + 18), ys: Array.from({ length: 17 }, (_, index) => 694 + index * 33) },
        { nums: Array.from({ length: 17 }, (_, index) => 68 - index), ys: Array.from({ length: 17 }, (_, index) => 78 + index * 33) },
        { nums: Array.from({ length: 17 }, (_, index) => 51 - index), ys: Array.from({ length: 17 }, (_, index) => 694 + index * 33) }
      ]
    : perSide === 3
      ? [
          { nums: [1, 2, 3], ys: [115, 155, 195] },
          { nums: [4, 5, 6], ys: [335, 375, 415] },
          { nums: [12, 11, 10], ys: [115, 155, 195] },
          { nums: [9, 8, 7], ys: [335, 375, 415] }
        ]
    : perSide === 16
      ? [
        { nums: Array.from({ length: 16 }, (_, index) => index + 1), ys: Array.from({ length: 16 }, (_, index) => 131 + index * 34) },
        { nums: Array.from({ length: 16 }, (_, index) => index + 17), ys: Array.from({ length: 16 }, (_, index) => 759 + index * 34) },
        { nums: Array.from({ length: 16 }, (_, index) => 64 - index), ys: Array.from({ length: 16 }, (_, index) => 131 + index * 34) },
        { nums: Array.from({ length: 16 }, (_, index) => 48 - index), ys: Array.from({ length: 16 }, (_, index) => 759 + index * 34) }
        ]
    : perSide === 12
      ? [
          { nums: [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12], ys: Array.from({ length: 12 }, (_, index) => 191 + index * 34) },
          { nums: [13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24], ys: Array.from({ length: 12 }, (_, index) => 635 + index * 34) },
          { nums: [48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37], ys: Array.from({ length: 12 }, (_, index) => 191 + index * 34) },
          { nums: [36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25], ys: Array.from({ length: 12 }, (_, index) => 635 + index * 34) }
        ]
    : perSide === 7
      ? [
          { nums: [1, 2, 3, 4, 5, 6, 7], ys: Array.from({ length: 7 }, (_, index) => 12 + index * 38) },
          { nums: [8, 9, 10, 11, 12, 13, 14], ys: Array.from({ length: 7 }, (_, index) => 360 + index * 38) },
          { nums: [28, 27, 26, 25, 24, 23, 22], ys: Array.from({ length: 7 }, (_, index) => 12 + index * 38) },
          { nums: [21, 20, 19, 18, 17, 16, 15], ys: Array.from({ length: 7 }, (_, index) => 360 + index * 38) }
        ]
    : perSide === 8
      ? [
          { nums: [1, 2, 3, 4, 5, 6, 7, 8], ys: Array.from({ length: 8 }, (_, index) => -18 + index * 38) },
          { nums: [9, 10, 11, 12, 13, 14, 15, 16], ys: Array.from({ length: 8 }, (_, index) => 352 + index * 38) },
          { nums: [32, 31, 30, 29, 28, 27, 26, 25], ys: Array.from({ length: 8 }, (_, index) => -18 + index * 38) },
          { nums: [24, 23, 22, 21, 20, 19, 18, 17], ys: Array.from({ length: 8 }, (_, index) => 352 + index * 38) }
        ]
      : [
          { nums: [1, 2, 3, 4, 5], ys: [70, 106, 142, 178, 214] },
          { nums: [6, 7, 8, 9, 10], ys: [316, 352, 388, 424, 460] },
          { nums: [20, 19, 18, 17, 16], ys: [70, 106, 142, 178, 214] },
          { nums: [15, 14, 13, 12, 11], ys: [316, 352, 388, 424, 460] }
        ];
  const groups = groupSpecs.map((spec, index) => ({ ...groupGeometry[index], ...spec }));
  const pinPoints = new Map();
  groups.forEach((group) => group.nums.forEach((number, index) => pinPoints.set(number, edgePin(group.start, group.end, index, group.nums.length))));
  const lastPinY = Math.max(...groups.flatMap((group) => group.ys));
  setAttrs(svg, { viewBox: `140 ${viewTop} 1120 ${lastPinY + 32 - viewTop}` });
  const pinOnePoint = pinPoints.get(1);
  const pinOneDotOffset = perSide === 7 ? 20 : perSide === 8 || perSide === 12 || perSide === 16 ? 13 : 19;
  if (pinOnePoint) add(svg, 'circle', { cx: pinOnePoint.x + pinOneDotOffset, cy: pinOnePoint.y + pinOneDotOffset, r: 4, fill: '#111718' });

  groups.forEach((group) => group.nums.forEach((number, index) => {
    const pin = pinMap.get(number);
    if (!pin) return;
    const point = pinPoints.get(number);
    const y = group.ys[index];
    const markerSize = perSide === 17 ? 16.5 : perSide === 7 || perSide === 8 ? 16.5 : perSide === 12 ? 18 : 20;
    const markerEdge = markerSize / Math.SQRT2;
    const wireDirection = group.vertex === 'top' ? -1 : 1;
    const markerVertexY = point.y + wireDirection * markerEdge;
    const pinNameGap = 44;
    const nameEdge = point.x + (group.side === 'left' ? -pinNameGap : pinNameGap);
    const labels = pin.labels.flatMap((label) => label.text.split('/').filter(Boolean).map((text) => ({ text, color: label.color })));
    const pinName = labels.shift() || { text: '', color: '' };
    const functions = labels;
    const labelScale = perSide === 17 ? 0.82 : perSide === 7 || perSide === 8 ? 0.826 : 1;
    const labelGap = 15 * labelScale;
    const mainWidth = Math.max(44, pinName.text.length * 6.8 + 10) * labelScale;
    const blocks = functions.map((label) => ({ label, width: Math.max(34, label.text.length * 6.8 + 16) * labelScale }));
    const mainX = group.side === 'left' ? nameEdge - mainWidth : nameEdge;
    const textX = nameEdge;
    add(svg, 'polyline', {
      points: `${point.x},${markerVertexY} ${point.x},${y} ${textX},${y}`,
      class: 'qfn-connector',
      stroke: resolvePinColor(pinName.color) || pinColorCodes.other
    });

    if (blocks.length) {
      const alternateWidth = blocks.reduce((total, block) => total + block.width, 0);
      const lineStart = group.side === 'left' ? mainX - alternateWidth - labelGap * blocks.length : mainX;
      const lineEnd = group.side === 'left' ? mainX + mainWidth : mainX + mainWidth + alternateWidth + labelGap * blocks.length;
      add(svg, 'line', { x1: lineStart, y1: y, x2: lineEnd, y2: y, class: 'qfn-label-connector' });
    }

    let cursor = mainX;
    const badge = (label, x, width, isPinName) => {
      const fill = resolvePinColor(label.color) || pinColorCodes.other;
      const badgeHeight = perSide === 17 ? 22.3 : perSide === 7 || perSide === 8 ? 22.3 : perSide === 12 || perSide === 16 ? 24 : 27;
      add(svg, 'rect', { x, y: y - badgeHeight / 2, width, height: badgeHeight, rx: 0, class: isPinName ? 'qfn-pin-name' : 'qfn-function', fill });
      add(svg, 'text', { x: x + width / 2, y: y + 1, class: isPinName ? 'qfn-badge-text qfn-pin-name-text' : 'qfn-badge-text', fill: pinLabelTextColor(label.color, '#101719') }, label.text);
    };
    if (group.side === 'left') {
      let x = mainX;
      badge(pinName, x, mainWidth, true, -1);
      blocks.forEach(({ label, width }) => {
        const nextX = x - labelGap - width;
        x = nextX;
        badge(label, x, width, false);
      });
    } else {
      badge(pinName, cursor, mainWidth, true, -1);
      cursor += mainWidth + labelGap;
      blocks.forEach(({ label, width }) => {
        badge(label, cursor, width, false);
        cursor += width + labelGap;
      });
    }

    const marker = add(svg, 'rect', { x: point.x - markerSize / 2, y: point.y - markerSize / 2, width: markerSize, height: markerSize, transform: `rotate(45 ${point.x} ${point.y})`, fill: '#c9cccb', stroke: '#14191a', 'stroke-width': 1.5 });
    if (pin.number === 1) marker.setAttribute('stroke', '#777');
    add(svg, 'text', { x: point.x, y: point.y + 1, class: 'qfn-pin-number' }, String(number));
  }));

  return svg;
}

function renderPinoutDiagram() {
  pinoutDiagram.replaceChildren();
  const selectedFamily = chipPartSelect.value;
  const selectedPackage = packageSelect.value;
  let chips = pinoutChips.filter((item) => selectedPackage
    ? item.packageName === selectedPackage
    : item.name === selectedFamily);
  if (selectedPackage && !chips.length) {
    const template = packageTemplates.find(([name]) => name === selectedPackage);
    if (template) {
      chips = [{
        name: `${template[0]} template`,
        partNumber: `${template[0]} template`,
        packageName: template[0],
        pins: Array.from({ length: template[1] }, (_, index) => ({
          number: index + 1,
          numberColor: '',
          labels: [{ text: `P_${index + 1}`, color: '' }]
        }))
      }];
    }
  }
  if (!chips.length) {
    const message = document.createElement('p');
    message.style.cssText = 'margin:0;color:var(--muted)';
    message.textContent = 'Choose a chip part or package to view pinouts.';
    pinoutDiagram.append(message);
    return;
  }
  const packageSet = document.createElement('div');
  packageSet.className = 'pinout-package-set';
  chips.forEach((chip) => {
  if (/^LQFP-64M?$/.test(chip.packageName)) {
    packageSet.append(makeQfnReferenceDiagram(chip));
    return;
  }
  if (/^(QFN-(12|20|28|32|48|68)|QFN-48x7|LQFP-48)$/.test(chip.packageName)) {
    packageSet.append(makeQfnReferenceDiagram(chip));
    return;
  }
  const maxPin = Math.max(...chip.pins.map((pin) => pin.number));
  const stage = document.createElement('div');
  const body = document.createElement('div');
  body.className = 'pinout-chip-body';
  const chipName = document.createElement('strong');
  chipName.textContent = formatPinoutPartNumber(chip);
  const packageName = document.createElement('span');
  packageName.className = 'pinout-package-name';
  packageName.textContent = chip.packageName;
  body.append(chipName, packageName);

  const usesFourSides = /^(QFN|LQFP)-/.test(chip.packageName);
  if (usesFourSides) {
    const perSide = maxPin / 4;
    const topPins = chip.pins.filter((pin) => pin.number > perSide * 3 && pin.number <= perSide * 4).sort((a, b) => b.number - a.number);
    const rightPins = chip.pins.filter((pin) => pin.number > perSide * 2 && pin.number <= perSide * 3).sort((a, b) => b.number - a.number);
    const bottomPins = chip.pins.filter((pin) => pin.number > perSide && pin.number <= perSide * 2).sort((a, b) => a.number - b.number);
    const leftPins = chip.pins.filter((pin) => pin.number > 0 && pin.number <= perSide).sort((a, b) => a.number - b.number);
    const centerPad = chip.pins.find((pin) => pin.number === 0);
    if (centerPad) {
      const pad = document.createElement('span');
      pad.style.cssText = 'position:absolute;bottom:6px;left:50%;z-index:2;padding:2px 5px;transform:translateX(-50%);border:1px solid #53675a;background:#23312e;color:#c7d0ca;font:7px var(--mono)';
      pad.textContent = `0 · ${centerPad.labels[0]?.text || 'VSS'}`;
      body.append(pad);
    }
    stage.className = 'pinout-stage pinout-qfn-stage';
    stage.style.setProperty('--side-pins', perSide);
    const top = document.createElement('div');
    top.className = 'pinout-side pinout-side-top';
    topPins.forEach((pin) => top.append(makePinElement(pin, 'top')));
    const left = document.createElement('div');
    left.className = 'pinout-side pinout-side-left';
    leftPins.forEach((pin) => left.append(makePinElement(pin, 'left')));
    const right = document.createElement('div');
    right.className = 'pinout-side pinout-side-right';
    rightPins.forEach((pin) => right.append(makePinElement(pin, 'right')));
    const bottom = document.createElement('div');
    bottom.className = 'pinout-side pinout-side-bottom';
    bottomPins.forEach((pin) => bottom.append(makePinElement(pin, 'bottom')));
    stage.append(top, left, body, right, bottom);
  } else {
    const midpoint = Math.ceil(maxPin / 2);
    const leftPins = chip.pins.filter((pin) => pin.number <= midpoint).sort((a, b) => a.number - b.number);
    const rightPins = chip.pins.filter((pin) => pin.number > midpoint).sort((a, b) => b.number - a.number);
    stage.className = 'pinout-stage';
    stage.style.setProperty('--pin-rows', Math.max(leftPins.length, rightPins.length));
    const left = document.createElement('div');
    left.className = 'pinout-side pinout-side-left';
    const right = document.createElement('div');
    right.className = 'pinout-side pinout-side-right';
    const pinRows = Math.max(leftPins.length, rightPins.length);
    stage.style.setProperty('--pin-row-height', '30px');
    body.style.setProperty('--pin-rows', pinRows);
    const heading = document.createElement('div');
    heading.style.cssText = 'position:absolute;top:-30px;left:50%;z-index:2;display:grid;gap:2px;width:max-content;max-width:168px;transform:translateX(-50%);text-align:center';
    heading.append(chipName.cloneNode(true));
    body.replaceChildren();
    const centerPackageName = packageName.cloneNode(true);
    body.append(centerPackageName);
    for (let index = 0; index < pinRows; index += 1) {
      const leftPin = leftPins[index];
      const rightPin = rightPins[index];
      left.append(leftPin ? makeAlternatePinLabels(leftPin, 'left') : document.createElement('div'));
      right.append(rightPin ? makeAlternatePinLabels(rightPin, 'right') : document.createElement('div'));

      const interiorRow = document.createElement('div');
      interiorRow.style.cssText = 'display:grid;grid-template-columns:24px minmax(0,1fr) 77px minmax(0,1fr) 24px;align-items:center';
      interiorRow.append(
        makeInteriorPinCell(leftPin, true),
        document.createElement('span'),
        document.createElement('span'),
        document.createElement('span'),
        makeInteriorPinCell(rightPin, true)
      );
      body.append(interiorRow);
    }
    body.classList.add('pinout-two-side-body');
    const center = document.createElement('div');
    center.style.cssText = 'position:relative;min-width:0';
    center.append(heading, body);
    stage.append(left, center, right);
  }
  stage.classList.add(`pinout-package-${chip.packageName.toLowerCase().replace(/[^a-z0-9]+/g, '-')}`);
  packageSet.append(stage);
  });
  pinoutDiagram.append(packageSet);
}

function renderBlockDiagram() {
  blockDiagram.replaceChildren();
  if (!blockChips.length) {
    const message = document.createElement('p');
    message.style.cssText = 'margin:0;padding:48px 20px;border:1px dashed #40584d;border-radius:12px;color:var(--muted);text-align:center';
    message.textContent = 'No block diagram data is available yet.';
    blockDiagram.append(message);
    return;
  }

  blockChips.forEach((chip) => {
    const block = document.createElement('article');
    block.style.cssText = 'width:100%;min-width:0;overflow:hidden;border:1px solid #40584d;border-radius:16px;background:#172524;box-shadow:0 18px 44px #0004';
    const header = document.createElement('h2');
    header.style.cssText = "display:grid;align-items:center;margin:0;padding:7px 12px;border-bottom:1px solid var(--accent);background:#263628;color:var(--accent);font:400 12px 'Space Grotesk',sans-serif;text-align:center";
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
      columns.style.display = 'grid';
      columns.style.gridTemplateColumns = `repeat(${columnRun.length}, minmax(110px, 1fr))`;
      columnRun.forEach((items) => {
        columnIndex += 1;
        const column = document.createElement('section');
        column.className = `block-group block-group-${columnIndex}`;
        column.style.cssText = 'min-width:0;margin:10px 5px;padding:12px 14px';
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
  const isDiagram = datasetName === 'Diagram';
  catalog.hidden = isBlock || isDiagram;
  blockView.hidden = !isBlock;
  diagramView.hidden = !isDiagram;
  if (isBlock) renderBlockDiagram();
  if (isDiagram) renderPinoutDiagram();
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
  if (datasetName !== 'Block' && datasetName !== 'Diagram') {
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
chipPartSelect.addEventListener('change', () => {
  packageSelect.value = '';
  renderPinoutDiagram();
});
packageSelect.addEventListener('change', renderPinoutDiagram);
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
else if (activeDataset === 'Diagram') renderPinoutDiagram();
else loadChips(activeDataset);
