// Fix ring arcs (path-based), restructure load, QS rings + larger text, display layout

storage.pctColor = function(pct) {
  if (pct >= 85) return '#FF8A80';
  if (pct >= 60) return '#FFD54F';
  return '#81C784';
};

storage.ringArcSvg = function(pct, color, trackOpacity = 0.16) {
  const p = Math.min(100, Math.max(0, pct));
  const cx = 18, cy = 18, r = 15.2, sw = 3.6;
  const track = `<circle cx="${cx}" cy="${cy}" r="${r}" fill="none" stroke="#FFFFFF" stroke-opacity="${trackOpacity}" stroke-width="${sw}"/>`;
  if (p <= 0.5) {
    return `<svg xmlns="http://www.w3.org/2000/svg" width="36" height="36" viewBox="0 0 36 36">${track}</svg>`;
  }
  if (p >= 99.5) {
    return `<svg xmlns="http://www.w3.org/2000/svg" width="36" height="36" viewBox="0 0 36 36">${track}` +
      `<circle cx="${cx}" cy="${cy}" r="${r}" fill="none" stroke="${color}" stroke-width="${sw}" stroke-linecap="round"/></svg>`;
  }
  const ang = p * 3.6;
  const toXY = (deg) => {
    const rad = (deg - 90) * Math.PI / 180;
    return { x: cx + r * Math.cos(rad), y: cy + r * Math.sin(rad) };
  };
  // draw clockwise from top (0) to ang
  const start = toXY(0);
  const end = toXY(ang);
  const large = ang > 180 ? 1 : 0;
  const d = `M ${start.x.toFixed(3)} ${start.y.toFixed(3)} A ${r} ${r} 0 ${large} 1 ${end.x.toFixed(3)} ${end.y.toFixed(3)}`;
  return `<svg xmlns="http://www.w3.org/2000/svg" width="36" height="36" viewBox="0 0 36 36">${track}` +
    `<path d="${d}" fill="none" stroke="${color}" stroke-width="${sw}" stroke-linecap="round"/></svg>`;
};

storage.mkRingProgress = function({ pct, size = 72, color, label, valueText }) {
  const p = Math.min(100, Math.max(0, pct));
  const col = color || storage.pctColor(p);
  const svg = storage.ringArcSvg(p, col);

  const box = penpot.createBoard();
  box.name = '环形/' + (label || 'pct');
  box.fills = [];
  const flex = box.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 6;
  flex.alignItems = 'center';
  flex.justifyContent = 'start';
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  const ringWrap = penpot.createBoard();
  ringWrap.name = '环';
  ringWrap.fills = [];
  ringWrap.resize(size, size);

  const g = penpot.createShapeFromSvg(svg);
  if (g) {
    g.name = 'svg-ring';
    // strip empty bg rect if present
    for (const ch of [...(g.children || [])]) {
      if ((ch.name || '').includes('base-background') || (ch.fills && ch.fills.length === 0 && ch.type === 'rectangle' && !(ch.strokes && ch.strokes.length))) {
        try { ch.remove(); } catch (e) {}
      }
    }
    ringWrap.appendChild(g);
    g.resize(size, size);
    penpotUtils.setParentXY(g, 0, 0);
  }

  const center = penpot.createBoard();
  center.name = '中心值';
  center.fills = [];
  const cf = center.addFlexLayout();
  cf.dir = 'row';
  cf.alignItems = 'center';
  cf.justifyContent = 'center';
  cf.horizontalSizing = 'fix';
  cf.verticalSizing = 'fix';
  const val = storage.mkLabel(valueText != null ? valueText : (Math.round(p) + '%'), Math.round(size * 0.2), { color: '#F1F3F4', bold: true });
  center.appendChild(val);
  center.resize(size, size);
  ringWrap.appendChild(center);
  penpotUtils.setParentXY(center, 0, 0);

  box.appendChild(ringWrap);
  if (ringWrap.layoutChild) {
    ringWrap.layoutChild.horizontalSizing = 'fix';
    ringWrap.layoutChild.verticalSizing = 'fix';
  }
  if (label) box.appendChild(storage.mkLabel(label, 12, { color: '#9AA0A6' }));
  box.resize(Math.max(size, 70), size + (label ? 22 : 0));
  return box;
};

storage.mkMeterRow = function({ title, pct, color, detail }) {
  const col = color || storage.pctColor(pct);
  const row = penpot.createBoard();
  row.name = '计量/' + title;
  row.fills = [];
  const flex = row.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 6;
  flex.alignItems = 'stretch';
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  const head = penpot.createBoard();
  head.fills = [];
  const hf = head.addFlexLayout();
  hf.dir = 'row';
  hf.alignItems = 'center';
  hf.justifyContent = 'space-between';
  hf.horizontalSizing = 'fill';
  hf.verticalSizing = 'fix';
  head.appendChild(storage.mkLabel(title, 13, { color: '#E8EAED', bold: true }));
  head.appendChild(storage.mkLabel((detail != null ? detail : (Math.round(pct) + '%')), 12, { color: col, bold: true }));
  head.resize(300, 18);
  row.appendChild(head);
  if (head.layoutChild) { head.layoutChild.horizontalSizing = 'fill'; head.layoutChild.verticalSizing = 'fix'; }

  const bar = storage.mkUsageBar({ pct, width: 300, color: col, name: title + '条' });
  bar.resize(300, 10);
  bar.borderRadius = 5;
  row.appendChild(bar);
  if (bar.layoutChild) bar.layoutChild.horizontalSizing = 'fill';

  row.resize(328, 36);
  return row;
};

// —— Display: tighter layout, dropdowns side-by-side ——
storage.mkDisplayDetail = function() {
  const panel = storage.mkDetailShell({ key: 'display', title: '画面', iconKind: 'display' });

  const scale = storage.mkQualityScale();
  panel.appendChild(scale);
  if (scale.layoutChild) scale.layoutChild.horizontalSizing = 'fill';

  const row = penpot.createBoard();
  row.name = '分辨率缩放行';
  row.fills = [];
  const rf = row.addFlexLayout();
  rf.dir = 'row';
  rf.columnGap = 10;
  rf.alignItems = 'stretch';
  rf.horizontalSizing = 'fill';
  rf.verticalSizing = 'fix';

  const half = Math.floor((328 - 10) / 2);
  const res = storage.mkDropdown({ label: '分辨率', value: '1920×1080', width: half });
  const zoom = storage.mkDropdown({ label: '缩放', value: '100%', width: half });
  row.appendChild(res);
  row.appendChild(zoom);
  if (res.layoutChild) { res.layoutChild.horizontalSizing = 'fill'; res.layoutChild.verticalSizing = 'fix'; }
  if (zoom.layoutChild) { zoom.layoutChild.horizontalSizing = 'fill'; zoom.layoutChild.verticalSizing = 'fix'; }
  row.resize(328, 70);
  panel.appendChild(row);
  if (row.layoutChild) { row.layoutChild.horizontalSizing = 'fill'; row.layoutChild.verticalSizing = 'fix'; }

  panel.resize(storage.QS.w, 280);
  return panel;
};

// —— Load detail: rings top, bars bottom (no duplicate of ring metrics as bars except listed) ——
storage.mkLoadDetail = function({ showDisk = true } = {}) {
  const panel = storage.mkDetailShell({ key: 'load', title: '负载', iconKind: 'load' });

  // Top rings: 处理器、温度、内存、电源
  const rings = penpot.createBoard();
  rings.name = '环形概览';
  rings.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.05 }];
  rings.borderRadius = 14;
  const rf = rings.addFlexLayout();
  rf.dir = 'row';
  rf.columnGap = 6;
  rf.alignItems = 'center';
  rf.justifyContent = 'space-around';
  rf.topPadding = 14;
  rf.bottomPadding = 12;
  rf.leftPadding = 6;
  rf.rightPadding = 6;
  rf.horizontalSizing = 'fill';
  rf.verticalSizing = 'fix';

  const ringItems = [
    { label: '处理器', pct: 18, color: '#81C784', valueText: '18%' },
    { label: '温度', pct: 40, color: '#81C784', valueText: '54°' }, // comfort scale ~30-90 → 40%
    { label: '内存', pct: 64, color: '#FFD54F', valueText: '64%' },
    { label: '电源', pct: 78, color: '#64B5F6', valueText: '78%' }
  ];
  for (const it of ringItems) {
    const ring = storage.mkRingProgress({
      pct: it.pct,
      size: 68,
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
  rings.resize(328, 112);
  panel.appendChild(rings);
  if (rings.layoutChild) { rings.layoutChild.horizontalSizing = 'fill'; rings.layoutChild.verticalSizing = 'fix'; }

  // Bottom bars: 内存占用、磁盘、电源、画面 — not repeating 处理器/温度
  const detail = penpot.createBoard();
  detail.name = '卡片/明细';
  detail.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.06 }];
  detail.borderRadius = 12;
  const df = detail.addFlexLayout();
  df.dir = 'column';
  df.rowGap = 12;
  df.alignItems = 'stretch';
  df.topPadding = 14;
  df.bottomPadding = 14;
  df.leftPadding = 14;
  df.rightPadding = 14;
  df.horizontalSizing = 'fill';
  df.verticalSizing = 'fix';

  detail.appendChild(storage.mkMeterRow({
    title: '内存占用',
    pct: 64,
    color: '#FFD54F',
    detail: '2.1 / 3.3 GB'
  }));

  if (showDisk) {
    detail.appendChild(storage.mkMeterRow({
      title: '磁盘',
      pct: 41,
      color: '#B0BEC5',
      detail: '6.2 / 15 GB'
    }));
  }

  detail.appendChild(storage.mkMeterRow({
    title: '电源',
    pct: 78,
    color: '#64B5F6',
    detail: '约 3 小时 20 分'
  }));

  // 画面 as quality continuum bar (平衡 ≈ 50%)
  detail.appendChild(storage.mkMeterRow({
    title: '画面',
    pct: 50,
    color: '#C5CAE9',
    detail: '平衡'
  }));

  // policy status row
  const policy = penpot.createBoard();
  policy.name = '电源策略';
  policy.fills = [{ fillColor: '#5C6BC0', fillOpacity: 0.16 }];
  policy.borderRadius = 10;
  const pf = policy.addFlexLayout();
  pf.dir = 'row';
  pf.alignItems = 'center';
  pf.justifyContent = 'space-between';
  pf.topPadding = 10;
  pf.bottomPadding = 10;
  pf.leftPadding = 12;
  pf.rightPadding = 12;
  pf.horizontalSizing = 'fill';
  pf.verticalSizing = 'fix';
  const polLeft = penpot.createBoard();
  polLeft.fills = [];
  const polf = polLeft.addFlexLayout();
  polf.dir = 'column';
  polf.rowGap = 2;
  polf.alignItems = 'start';
  polLeft.appendChild(storage.mkLabel('电源策略', 12, { color: '#9AA0A6' }));
  polLeft.appendChild(storage.mkLabel('平衡', 14, { color: '#C5CAE9', bold: true }));
  policy.appendChild(polLeft);
  if (polLeft.layoutChild) polLeft.layoutChild.horizontalSizing = 'fill';
  policy.appendChild(storage.mkStatusChip({ text: '平衡', color: '#5C6BC0' }));
  policy.resize(300, 52);
  detail.appendChild(policy);
  if (policy.layoutChild) { policy.layoutChild.horizontalSizing = 'fill'; policy.layoutChild.verticalSizing = 'fix'; }

  const detailH = showDisk ? 250 : 210;
  detail.resize(328, detailH);
  panel.appendChild(detail);
  if (detail.layoutChild) { detail.layoutChild.horizontalSizing = 'fill'; detail.layoutChild.verticalSizing = 'fix'; }

  panel.resize(storage.QS.w, showDisk ? 480 : 440);
  return panel;
};

// —— QS: larger text ——
storage.QS.icon = 30;
storage.QS.tileH = 108;
storage.QS.titleSize = 18;
storage.QS.statusSize = 16;
storage.QS.headerSize = 20;

storage.mkQsTile = function({ key, title, status, iconKind, level = 'ok', powered = null }) {
  const isOn = powered === true;
  const isOff = powered === false;

  const iconColor = level === 'crit' ? '#FF8A80'
    : level === 'warn' ? '#FFD54F'
    : isOff ? '#8A9099'
    : isOn ? '#FFFFFF'
    : '#F3F5F8';
  const titleColor = isOff ? '#9AA0A6' : '#FFFFFF';
  const statusColor = level === 'crit' ? '#FF8A80'
    : level === 'warn' ? '#FFD54F'
    : isOn ? '#E8EAFF'
    : isOff ? '#6B7280'
    : '#B4BCC8';

  const tile = penpot.createBoard();
  tile.name = '磁贴/' + key;

  if (isOn) {
    tile.fills = [{ fillColor: '#4F5DC8', fillOpacity: 1 }];
    tile.strokes = [];
  } else if (isOff || level === 'crit') {
    tile.fills = [{ fillColor: '#252B36', fillOpacity: 1 }];
    tile.strokes = [{ strokeColor: level === 'crit' ? '#FF8A80' : '#FFFFFF', strokeOpacity: level === 'crit' ? 0.35 : 0.06, strokeWidth: 1, strokeAlignment: 'inner', strokeStyle: 'solid' }];
  } else {
    tile.fills = [{ fillColor: '#2A313E', fillOpacity: 1 }];
    tile.strokes = [{ strokeColor: '#FFFFFF', strokeOpacity: 0.08, strokeWidth: 1, strokeAlignment: 'inner', strokeStyle: 'solid' }];
  }
  tile.borderRadius = 14;

  const flex = tile.addFlexLayout();
  flex.dir = 'row';
  flex.alignItems = 'center';
  flex.justifyContent = 'space-between';
  flex.columnGap = 8;
  flex.topPadding = 14;
  flex.bottomPadding = 14;
  flex.leftPadding = 14;
  flex.rightPadding = 12;
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  const left = penpot.createBoard();
  left.name = '左';
  left.fills = [];
  const lf = left.addFlexLayout();
  lf.dir = 'column';
  lf.rowGap = 10;
  lf.alignItems = 'start';
  lf.justifyContent = 'center';
  lf.horizontalSizing = 'fill';
  lf.verticalSizing = 'auto';

  const ic = storage.mkIcon(iconKind, iconColor, storage.QS.icon);
  left.appendChild(ic);
  if (ic.layoutChild) {
    ic.layoutChild.horizontalSizing = 'fix';
    ic.layoutChild.verticalSizing = 'fix';
  }
  left.appendChild(storage.mkLabel(title, storage.QS.titleSize || 18, { color: titleColor, bold: true }));
  tile.appendChild(left);
  if (left.layoutChild) {
    left.layoutChild.horizontalSizing = 'fill';
    left.layoutChild.verticalSizing = 'auto';
  }

  const right = penpot.createBoard();
  right.name = '右';
  right.fills = [];
  const rf = right.addFlexLayout();
  rf.dir = 'row';
  rf.alignItems = 'center';
  rf.justifyContent = 'end';
  rf.columnGap = 2;
  rf.horizontalSizing = 'auto';
  rf.verticalSizing = 'fix';

  right.appendChild(storage.mkLabel(status || '', storage.QS.statusSize || 16, { color: statusColor, bold: true }));
  right.appendChild(storage.mkLabel('›', 20, { color: isOff ? '#5C6370' : (isOn ? '#C5CAE9' : '#8B93A1') }));
  right.resize(80, 30);
  tile.appendChild(right);
  if (right.layoutChild) {
    right.layoutChild.horizontalSizing = 'auto';
    right.layoutChild.verticalSizing = 'fix';
  }

  tile.resize(170, storage.QS.tileH);
  return tile;
};

// QS load tile: 4 rings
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
  left.appendChild(storage.mkLabel('负载', storage.QS.titleSize || 18, { color: '#FFFFFF', bold: true }));
  head.appendChild(left);

  const right = penpot.createBoard();
  right.fills = [];
  const rf = right.addFlexLayout();
  rf.dir = 'row';
  rf.alignItems = 'center';
  rf.columnGap = 6;
  right.appendChild(storage.mkStatusChip({ text: '平衡', color: '#5C6BC0' }));
  right.appendChild(storage.mkLabel('›', 20, { color: '#8B93A1' }));
  head.appendChild(right);
  head.resize(320, 28);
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

  const items = [
    { label: '处理器', pct: 18, color: '#81C784', valueText: '18%' },
    { label: '温度', pct: 40, color: '#81C784', valueText: '54°' },
    { label: '内存', pct: 64, color: '#FFD54F', valueText: '64%' },
    { label: '电源', pct: 78, color: '#64B5F6', valueText: '78%' }
  ];
  for (const it of items) {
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
  header.appendChild(storage.mkLabel('本机状态', storage.QS.headerSize || 20, { color: '#FFFFFF', bold: true }));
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
  oskLeft.appendChild(storage.mkLabel('屏幕键盘', storage.QS.titleSize || 18, { color: '#FFFFFF', bold: true }));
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

// cleanup ring test
try {
  const t = penpotUtils.findShape(s => s.name === '_ring-test');
  if (t) t.remove();
} catch (e) {}

return { ok: true, ringFixed: true, qsTitle: storage.QS.titleSize, loadH: 140 };
