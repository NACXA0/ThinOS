// 1) QS load tile: restore rings
// 2) Load detail: no inner card wrapper
// 3) Five-step numbers aligned under segments
// 4) Display: resolution & scale each full row

storage.mkFiveStepScale = function({ activeIndex = 2, width = 300 } = {}) {
  const wrap = penpot.createBoard();
  wrap.name = '画面档位';
  wrap.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.06 }];
  wrap.borderRadius = 12;
  const flex = wrap.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 10;
  flex.alignItems = 'stretch';
  flex.topPadding = 14;
  flex.bottomPadding = 14;
  flex.leftPadding = 14;
  flex.rightPadding = 14;
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  const ends = penpot.createBoard();
  ends.name = '两端';
  ends.fills = [];
  const ef = ends.addFlexLayout();
  ef.dir = 'row';
  ef.alignItems = 'center';
  ef.justifyContent = 'space-between';
  ef.horizontalSizing = 'fill';
  ef.verticalSizing = 'fix';
  ends.appendChild(storage.mkLabel('高质量', 12, { color: '#C5CAE9', bold: true }));
  ends.appendChild(storage.mkLabel('性能', 12, { color: '#9AA0A6' }));
  ends.resize(width, 18);
  wrap.appendChild(ends);
  if (ends.layoutChild) { ends.layoutChild.horizontalSizing = 'fill'; ends.layoutChild.verticalSizing = 'fix'; }

  // Shared 5-column grid so segments and numbers share the same cell widths
  const grid = penpot.createBoard();
  grid.name = '五段网格';
  grid.fills = [];
  const gf = grid.addFlexLayout();
  gf.dir = 'column';
  gf.rowGap = 8;
  gf.alignItems = 'stretch';
  gf.horizontalSizing = 'fill';
  gf.verticalSizing = 'fix';

  const segRow = penpot.createBoard();
  segRow.name = '五段档位';
  segRow.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.08 }];
  segRow.borderRadius = 10;
  const srf = segRow.addFlexLayout();
  srf.dir = 'row';
  srf.columnGap = 3;
  srf.alignItems = 'stretch';
  srf.topPadding = 3;
  srf.bottomPadding = 3;
  srf.leftPadding = 3;
  srf.rightPadding = 3;
  srf.horizontalSizing = 'fill';
  srf.verticalSizing = 'fix';

  for (let i = 0; i < 5; i++) {
    const on = i === activeIndex;
    const seg = penpot.createBoard();
    seg.name = '段/' + (i + 1);
    seg.fills = [{ fillColor: on ? '#5C6BC0' : '#FFFFFF', fillOpacity: on ? 1 : 0.06 }];
    seg.borderRadius = 8;
    seg.resize(40, 22);
    segRow.appendChild(seg);
    if (seg.layoutChild) {
      seg.layoutChild.horizontalSizing = 'fill';
      seg.layoutChild.verticalSizing = 'fill';
    }
  }
  segRow.resize(width, 28);
  grid.appendChild(segRow);
  if (segRow.layoutChild) { segRow.layoutChild.horizontalSizing = 'fill'; segRow.layoutChild.verticalSizing = 'fix'; }

  // Numbers: same 5 equal columns with matching horizontal padding as segRow (3px)
  const numRow = penpot.createBoard();
  numRow.name = '档位序号';
  numRow.fills = [];
  const nrf = numRow.addFlexLayout();
  nrf.dir = 'row';
  nrf.columnGap = 3;
  nrf.alignItems = 'center';
  nrf.leftPadding = 3;
  nrf.rightPadding = 3;
  nrf.horizontalSizing = 'fill';
  nrf.verticalSizing = 'fix';

  for (let i = 1; i <= 5; i++) {
    const on = i - 1 === activeIndex;
    const cell = penpot.createBoard();
    cell.name = '号/' + i;
    cell.fills = [];
    const cf = cell.addFlexLayout();
    cf.dir = 'row';
    cf.alignItems = 'center';
    cf.justifyContent = 'center';
    cf.horizontalSizing = 'fill';
    cf.verticalSizing = 'fix';
    cell.appendChild(storage.mkLabel(String(i), 11, { color: on ? '#C5CAE9' : '#6B7280', bold: on }));
    cell.resize(40, 16);
    numRow.appendChild(cell);
    if (cell.layoutChild) {
      cell.layoutChild.horizontalSizing = 'fill';
      cell.layoutChild.verticalSizing = 'fix';
    }
  }
  numRow.resize(width, 16);
  grid.appendChild(numRow);
  if (numRow.layoutChild) { numRow.layoutChild.horizontalSizing = 'fill'; numRow.layoutChild.verticalSizing = 'fix'; }

  grid.resize(width, 52);
  wrap.appendChild(grid);
  if (grid.layoutChild) { grid.layoutChild.horizontalSizing = 'fill'; grid.layoutChild.verticalSizing = 'fix'; }

  wrap.resize(width + 28, 110);
  return wrap;
};

storage.mkQualityScale = function() {
  return storage.mkFiveStepScale({ activeIndex: 2, width: 300 });
};

storage.mkPowerPolicyControl = function({ activeIndex = 1, width = 300, flat = true } = {}) {
  const wrap = penpot.createBoard();
  wrap.name = '电源策略';
  wrap.fills = flat ? [] : [{ fillColor: '#FFFFFF', fillOpacity: 0.06 }];
  wrap.borderRadius = flat ? 0 : 12;
  const flex = wrap.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 10;
  flex.alignItems = 'stretch';
  flex.topPadding = flat ? 4 : 12;
  flex.bottomPadding = flat ? 0 : 12;
  flex.leftPadding = flat ? 0 : 14;
  flex.rightPadding = flat ? 0 : 14;
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  wrap.appendChild(storage.mkLabel('电源策略', 13, { color: '#E8EAED', bold: true }));

  const seg = storage.mkSegmentedBar({
    segments: [
      { key: 'eco', label: '节能' },
      { key: 'bal', label: '平衡' },
      { key: 'perf', label: '性能' }
    ],
    activeIndex,
    width,
    height: 40,
    name: '策略三段',
    activeColor: '#5C6BC0',
    showLabels: true
  });
  wrap.appendChild(seg);
  if (seg.layoutChild) { seg.layoutChild.horizontalSizing = 'fill'; seg.layoutChild.verticalSizing = 'fix'; }

  wrap.resize(width, flat ? 66 : 90);
  return wrap;
};

// Load detail: meters + policy directly on panel (no inner card)
storage.mkLoadDetail = function({ showDisk = true } = {}) {
  const panel = storage.mkDetailShell({ key: 'load', title: '负载', iconKind: 'load' });

  // bump gap a bit for flat list
  if (panel.flex) panel.flex.rowGap = 14;

  panel.appendChild(storage.mkMeterRow({ title: '处理器', pct: 18, color: '#81C784', detail: '18% · 4 核' }));
  panel.appendChild(storage.mkMeterRow({ title: '内存', pct: 64, color: '#FFD54F', detail: '2.1 / 3.3 GB' }));
  panel.appendChild(storage.mkMeterRow({ title: '电源', pct: 78, color: '#64B5F6', detail: '78% · 约 3 小时 20 分' }));
  if (showDisk) {
    panel.appendChild(storage.mkMeterRow({ title: '磁盘', pct: 41, color: '#B0BEC5', detail: '6.2 / 15 GB' }));
  }

  const policy = storage.mkPowerPolicyControl({ activeIndex: 1, width: 328, flat: true });
  panel.appendChild(policy);
  if (policy.layoutChild) { policy.layoutChild.horizontalSizing = 'fill'; policy.layoutChild.verticalSizing = 'fix'; }

  // mark meter rows fill
  for (const child of (panel.children || [])) {
    if (child.layoutChild && (child.name || '').startsWith('计量/')) {
      child.layoutChild.horizontalSizing = 'fill';
      child.layoutChild.verticalSizing = 'fix';
    }
  }

  panel.resize(storage.QS.w, showDisk ? 420 : 370);
  return panel;
};

// QS load tile: rings restored
storage.mkLoadTile = function() {
  const tile = penpot.createBoard();
  tile.name = '磁贴/load';
  tile.fills = [{ fillColor: '#2A313E', fillOpacity: 1 }];
  tile.strokes = [{ strokeColor: '#FFFFFF', strokeOpacity: 0.08, strokeWidth: 1, strokeAlignment: 'inner', strokeStyle: 'solid' }];
  tile.borderRadius = 14;

  const flex = tile.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 8;
  flex.alignItems = 'stretch';
  flex.topPadding = 12;
  flex.bottomPadding = 10;
  flex.leftPadding = 12;
  flex.rightPadding = 12;
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  const head = penpot.createBoard();
  head.name = '头';
  head.fills = [];
  const hf = head.addFlexLayout();
  hf.dir = 'row';
  hf.alignItems = 'center';
  hf.justifyContent = 'space-between';
  hf.horizontalSizing = 'fill';
  hf.verticalSizing = 'fix';

  const left = penpot.createBoard();
  left.fills = [];
  const lf = left.addFlexLayout();
  lf.dir = 'row';
  lf.alignItems = 'center';
  lf.columnGap = 8;
  const ic = storage.mkIcon('load', '#F3F5F8', 24);
  left.appendChild(ic);
  if (ic.layoutChild) { ic.layoutChild.horizontalSizing = 'fix'; ic.layoutChild.verticalSizing = 'fix'; }
  left.appendChild(storage.mkLabel('负载', storage.QS.titleSize || 19, { color: '#FFFFFF', bold: true }));
  head.appendChild(left);
  head.appendChild(storage.mkLabel('›', 20, { color: '#8B93A1' }));
  head.resize(320, 26);
  tile.appendChild(head);
  if (head.layoutChild) {
    head.layoutChild.horizontalSizing = 'fill';
    head.layoutChild.verticalSizing = 'fix';
  }

  const rings = penpot.createBoard();
  rings.name = '环形行';
  rings.fills = [];
  const rgf = rings.addFlexLayout();
  rgf.dir = 'row';
  rgf.columnGap = 4;
  rgf.alignItems = 'center';
  rgf.justifyContent = 'space-around';
  rgf.horizontalSizing = 'fill';
  rgf.verticalSizing = 'fix';

  for (const it of [
    { label: '处理器', pct: 18, color: '#81C784', valueText: '18%' },
    { label: '内存', pct: 64, color: '#FFD54F', valueText: '64%' },
    { label: '电源', pct: 78, color: '#64B5F6', valueText: '78%' }
  ]) {
    const ring = storage.mkRingProgress({
      pct: it.pct,
      size: 56,
      color: it.color,
      label: it.label,
      valueText: it.valueText
    });
    rings.appendChild(ring);
    if (ring.layoutChild) {
      ring.layoutChild.horizontalSizing = 'fill';
      ring.layoutChild.verticalSizing = 'fix';
    }
  }
  rings.resize(328, 86);
  tile.appendChild(rings);
  if (rings.layoutChild) {
    rings.layoutChild.horizontalSizing = 'fill';
    rings.layoutChild.verticalSizing = 'fix';
  }

  tile.resize(storage.QS.w - storage.QS.pad * 2, 140);
  return tile;
};

storage.mkDisplayDetail = function() {
  const panel = storage.mkDetailShell({ key: 'display', title: '画面', iconKind: 'display' });

  const scale = storage.mkQualityScale();
  panel.appendChild(scale);
  if (scale.layoutChild) scale.layoutChild.horizontalSizing = 'fill';

  const res = storage.mkDropdown({ label: '分辨率', value: '1920 × 1080', width: 328 });
  panel.appendChild(res);
  if (res.layoutChild) { res.layoutChild.horizontalSizing = 'fill'; res.layoutChild.verticalSizing = 'fix'; }

  const zoom = storage.mkDropdown({ label: '缩放', value: '100%', width: 328 });
  panel.appendChild(zoom);
  if (zoom.layoutChild) { zoom.layoutChild.horizontalSizing = 'fill'; zoom.layoutChild.verticalSizing = 'fix'; }

  panel.resize(storage.QS.w, 360);
  return panel;
};

// Ensure QS uses updated load tile height
storage.mkQuickSettings = function({ name = '快捷设置', preset = 'healthy' } = {}) {
  const isWarn = preset === 'warnNet';
  const netOn = !isWarn;
  const btOn = true;
  const loadH = 140;

  const panel = penpot.createBoard();
  panel.name = name;
  panel.fills = [{ fillColor: '#141820', fillOpacity: 0.98 }];
  panel.strokes = [{ strokeColor: '#FFFFFF', strokeOpacity: 0.08, strokeWidth: 1, strokeAlignment: 'inner', strokeStyle: 'solid' }];
  panel.borderRadius = 18;
  panel.shadows = [{
    style: 'drop-shadow',
    color: { color: '#000000', opacity: 0.55 },
    offsetX: 0, offsetY: 18, blur: 42, spread: 0
  }];
  const flex = panel.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 12;
  flex.alignItems = 'stretch';
  flex.topPadding = storage.QS.pad;
  flex.bottomPadding = storage.QS.pad;
  flex.leftPadding = storage.QS.pad;
  flex.rightPadding = storage.QS.pad;
  flex.horizontalSizing = 'fix';
  flex.verticalSizing = 'fix';

  const header = penpot.createBoard();
  header.name = '标题栏';
  header.fills = [];
  const hf = header.addFlexLayout();
  hf.dir = 'row'; hf.alignItems = 'center';
  hf.horizontalSizing = 'fill'; hf.verticalSizing = 'fix';
  header.appendChild(storage.mkLabel('本机状态', storage.QS.headerSize || 22, { color: '#FFFFFF', bold: true }));
  header.resize(storage.QS.w - storage.QS.pad * 2, 30);
  panel.appendChild(header);
  if (header.layoutChild) {
    header.layoutChild.horizontalSizing = 'fill';
    header.layoutChild.verticalSizing = 'fix';
  }

  const grid = penpot.createBoard();
  grid.name = '磁贴网格';
  grid.fills = [];
  const gf = grid.addFlexLayout();
  gf.dir = 'column';
  gf.rowGap = storage.QS.tileGap;
  gf.alignItems = 'stretch';
  gf.horizontalSizing = 'fill';
  gf.verticalSizing = 'fix';

  const tw = (storage.QS.w - storage.QS.pad * 2 - storage.QS.tileGap) / 2;
  const tileDefs = [
    { key: 'net', title: '网络', status: netOn ? '12ms' : '断开', iconKind: netOn ? 'ethernet' : 'netOff', level: netOn ? 'ok' : 'crit', powered: netOn },
    { key: 'bt', title: '蓝牙', status: btOn ? '3' : '关', iconKind: 'bt', level: 'ok', powered: btOn },
    { key: 'audio', title: '音频', status: '72%', iconKind: 'audio', level: 'ok' },
    { key: 'display', title: '画面', status: '平衡', iconKind: 'display', level: 'ok' }
  ];

  for (let i = 0; i < tileDefs.length; i += 2) {
    const row = penpot.createBoard();
    row.name = '行' + (i / 2);
    row.fills = [];
    const rowf = row.addFlexLayout();
    rowf.dir = 'row';
    rowf.columnGap = storage.QS.tileGap;
    rowf.alignItems = 'stretch';
    rowf.horizontalSizing = 'fill';
    rowf.verticalSizing = 'fix';
    const t1 = storage.mkQsTile(tileDefs[i]);
    t1.resize(tw, storage.QS.tileH);
    row.appendChild(t1);
    if (t1.layoutChild) { t1.layoutChild.horizontalSizing = 'fill'; t1.layoutChild.verticalSizing = 'fix'; }
    if (tileDefs[i + 1]) {
      const t2 = storage.mkQsTile(tileDefs[i + 1]);
      t2.resize(tw, storage.QS.tileH);
      row.appendChild(t2);
      if (t2.layoutChild) { t2.layoutChild.horizontalSizing = 'fill'; t2.layoutChild.verticalSizing = 'fix'; }
    }
    row.resize(storage.QS.w - storage.QS.pad * 2, storage.QS.tileH);
    grid.appendChild(row);
    if (row.layoutChild) { row.layoutChild.horizontalSizing = 'fill'; row.layoutChild.verticalSizing = 'fix'; }
  }

  const loadTile = storage.mkLoadTile();
  grid.appendChild(loadTile);
  if (loadTile.layoutChild) {
    loadTile.layoutChild.horizontalSizing = 'fill';
    loadTile.layoutChild.verticalSizing = 'fix';
  }

  const gridH = 2 * storage.QS.tileH + loadH + 3 * storage.QS.tileGap;
  grid.resize(storage.QS.w - storage.QS.pad * 2, gridH);
  panel.appendChild(grid);
  if (grid.layoutChild) { grid.layoutChild.horizontalSizing = 'fill'; grid.layoutChild.verticalSizing = 'fix'; }

  const oskRow = penpot.createBoard();
  oskRow.name = '快捷/屏幕键盘';
  oskRow.fills = [{ fillColor: '#2A313E', fillOpacity: 1 }];
  oskRow.borderRadius = 12;
  const orf = oskRow.addFlexLayout();
  orf.dir = 'row'; orf.alignItems = 'center'; orf.justifyContent = 'space-between';
  orf.topPadding = 12; orf.bottomPadding = 12; orf.leftPadding = 14; orf.rightPadding = 14;
  orf.horizontalSizing = 'fill'; orf.verticalSizing = 'fix';
  const oskLeft = penpot.createBoard();
  oskLeft.fills = [];
  const olf = oskLeft.addFlexLayout();
  olf.dir = 'row'; olf.alignItems = 'center'; olf.columnGap = 10;
  const oskIc = storage.mkIcon('osk', '#F3F5F8', 26);
  oskLeft.appendChild(oskIc);
  if (oskIc.layoutChild) { oskIc.layoutChild.horizontalSizing = 'fix'; oskIc.layoutChild.verticalSizing = 'fix'; }
  oskLeft.appendChild(storage.mkLabel('屏幕键盘', storage.QS.titleSize || 19, { color: '#FFFFFF', bold: true }));
  oskRow.appendChild(oskLeft);
  const oskSw = storage.mkSwitch({ on: false, name: '屏幕键盘 Switch' });
  oskRow.appendChild(oskSw);
  if (oskSw.layoutChild) { oskSw.layoutChild.horizontalSizing = 'fix'; oskSw.layoutChild.verticalSizing = 'fix'; }
  oskRow.resize(storage.QS.w - storage.QS.pad * 2, 52);
  panel.appendChild(oskRow);
  if (oskRow.layoutChild) { oskRow.layoutChild.horizontalSizing = 'fill'; oskRow.layoutChild.verticalSizing = 'fix'; }

  const h = storage.QS.pad * 2 + 30 + 12 + gridH + 12 + 52;
  panel.resize(storage.QS.w, h);
  return panel;
};

return { ok: true };
