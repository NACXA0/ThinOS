// 1) Audio: OS device names only
// 2) Display: dropdowns for resolution/scale; remove 「画质与性能」
// 3) Load: ring + bar progress; policy as colored status

storage.pctColor = function(pct) {
  if (pct >= 85) return '#FF8A80';
  if (pct >= 60) return '#FFD54F';
  return '#81C784';
};

storage.mkRingProgress = function({ pct, size = 72, color, label, valueText }) {
  const p = Math.min(100, Math.max(0, pct));
  const col = color || storage.pctColor(p);
  const r = 15.5;
  const c = 2 * Math.PI * r;
  const dash = (p / 100) * c;
  const gap = Math.max(0.01, c - dash);
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="36" height="36" viewBox="0 0 36 36">` +
    `<circle cx="18" cy="18" r="${r}" fill="none" stroke="#FFFFFF" stroke-opacity="0.12" stroke-width="3.2"/>` +
    `<circle cx="18" cy="18" r="${r}" fill="none" stroke="${col}" stroke-width="3.2" stroke-linecap="round" ` +
    `stroke-dasharray="${dash.toFixed(2)} ${gap.toFixed(2)}" transform="rotate(-90 18 18)"/>` +
    `</svg>`;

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
    ringWrap.appendChild(g);
    g.resize(size, size);
    penpotUtils.setParentXY(g, 0, 0);
  }

  const center = penpot.createBoard();
  center.name = '中心值';
  center.fills = [];
  const cf = center.addFlexLayout();
  cf.dir = 'column';
  cf.alignItems = 'center';
  cf.justifyContent = 'center';
  cf.horizontalSizing = 'fix';
  cf.verticalSizing = 'fix';
  center.appendChild(storage.mkLabel(valueText != null ? valueText : (Math.round(p) + '%'), 13, { color: '#F1F3F4', bold: true }));
  center.resize(size, size);
  ringWrap.appendChild(center);
  penpotUtils.setParentXY(center, 0, 0);

  box.appendChild(ringWrap);
  if (ringWrap.layoutChild) {
    ringWrap.layoutChild.horizontalSizing = 'fix';
    ringWrap.layoutChild.verticalSizing = 'fix';
  }
  if (label) box.appendChild(storage.mkLabel(label, 12, { color: '#9AA0A6' }));
  box.resize(Math.max(size, 64), size + (label ? 22 : 0));
  return box;
};

storage.mkStatusChip = function({ text, color = '#81C784', iconKind }) {
  const chip = penpot.createBoard();
  chip.name = '状态/' + text;
  chip.fills = [{ fillColor: color, fillOpacity: 0.18 }];
  chip.borderRadius = 8;
  const flex = chip.addFlexLayout();
  flex.dir = 'row';
  flex.alignItems = 'center';
  flex.justifyContent = 'center';
  flex.columnGap = 6;
  flex.topPadding = 6;
  flex.bottomPadding = 6;
  flex.leftPadding = 10;
  flex.rightPadding = 10;
  flex.horizontalSizing = 'fix';
  flex.verticalSizing = 'fix';
  if (iconKind) {
    const ic = storage.mkIcon(iconKind, color, 14);
    chip.appendChild(ic);
    if (ic.layoutChild) { ic.layoutChild.horizontalSizing = 'fix'; ic.layoutChild.verticalSizing = 'fix'; }
  }
  chip.appendChild(storage.mkLabel(text, 12, { color, bold: true }));
  chip.resize(Math.max(72, text.length * 14 + (iconKind ? 36 : 20)), 28);
  return chip;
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
  head.appendChild(storage.mkLabel(Math.round(pct) + '%' + (detail ? ' · ' + detail : ''), 12, { color: col, bold: true }));
  head.resize(300, 18);
  row.appendChild(head);
  if (head.layoutChild) { head.layoutChild.horizontalSizing = 'fill'; head.layoutChild.verticalSizing = 'fix'; }

  const bar = storage.mkUsageBar({ pct, width: 300, color: col, name: title + '条' });
  bar.resize(300, 10);
  // thicker track
  bar.borderRadius = 5;
  row.appendChild(bar);
  if (bar.layoutChild) bar.layoutChild.horizontalSizing = 'fill';

  row.resize(328, 36);
  return row;
};

storage.mkDropdown = function({ label, value, width = 328 }) {
  const wrap = penpot.createBoard();
  wrap.name = '下拉/' + label;
  wrap.fills = [];
  const flex = wrap.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 8;
  flex.alignItems = 'stretch';
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  wrap.appendChild(storage.mkLabel(label, 12, { color: '#8B909A' }));

  const btn = penpot.createBoard();
  btn.name = '触发器';
  btn.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.08 }];
  btn.strokes = [{ strokeColor: '#FFFFFF', strokeOpacity: 0.12, strokeWidth: 1, strokeAlignment: 'inner', strokeStyle: 'solid' }];
  btn.borderRadius = 10;
  const bf = btn.addFlexLayout();
  bf.dir = 'row';
  bf.alignItems = 'center';
  bf.justifyContent = 'space-between';
  bf.columnGap = 10;
  bf.topPadding = 12;
  bf.bottomPadding = 12;
  bf.leftPadding = 14;
  bf.rightPadding = 12;
  bf.horizontalSizing = 'fill';
  bf.verticalSizing = 'fix';

  btn.appendChild(storage.mkLabel(value, 14, { color: '#E8EAED', bold: true }));
  const chev = storage.mkLabel('▾', 14, { color: '#9AA0A6' });
  btn.appendChild(chev);
  btn.resize(width, 44);
  wrap.appendChild(btn);
  if (btn.layoutChild) {
    btn.layoutChild.horizontalSizing = 'fill';
    btn.layoutChild.verticalSizing = 'fix';
  }

  wrap.resize(width, 70);
  return wrap;
};

storage.mkQualityScale = function() {
  const pct = 50;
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
  ef.dir = 'row'; ef.alignItems = 'center'; ef.justifyContent = 'space-between';
  ef.horizontalSizing = 'fill'; ef.verticalSizing = 'fix';
  ends.appendChild(storage.mkLabel('高质量', 12, { color: '#C5CAE9', bold: true }));
  ends.appendChild(storage.mkLabel('性能', 12, { color: '#9AA0A6' }));
  ends.resize(300, 18);
  wrap.appendChild(ends);
  if (ends.layoutChild) { ends.layoutChild.horizontalSizing = 'fill'; ends.layoutChild.verticalSizing = 'fix'; }

  const slider = storage.mkSlider({ pct, width: 300, name: '画质滑块' });
  wrap.appendChild(slider);
  if (slider.layoutChild) { slider.layoutChild.horizontalSizing = 'fill'; slider.layoutChild.verticalSizing = 'fix'; }

  wrap.resize(328, 78);
  return wrap;
};

storage.mkAudioDetail = function() {
  const panel = storage.mkDetailShell({ key: 'audio', title: '音频', iconKind: 'audio' });
  const volPct = 72;

  const vol = penpot.createBoard();
  vol.name = '音量';
  vol.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.06 }];
  vol.borderRadius = 12;
  const vf = vol.addFlexLayout();
  vf.dir = 'row';
  vf.alignItems = 'center';
  vf.columnGap = 10;
  vf.topPadding = 12;
  vf.bottomPadding = 12;
  vf.leftPadding = 12;
  vf.rightPadding = 12;
  vf.horizontalSizing = 'fill';
  vf.verticalSizing = 'fix';

  const ic = storage.mkIcon('audio', '#E8EAED', 18);
  vol.appendChild(ic);
  if (ic.layoutChild) { ic.layoutChild.horizontalSizing = 'fix'; ic.layoutChild.verticalSizing = 'fix'; }

  const slider = storage.mkSlider({ pct: volPct, width: 210, name: '音量滑块' });
  vol.appendChild(slider);
  if (slider.layoutChild) {
    slider.layoutChild.horizontalSizing = 'fill';
    slider.layoutChild.verticalSizing = 'fix';
  }

  const pctBadge = penpot.createBoard();
  pctBadge.name = '百分比';
  pctBadge.fills = [{ fillColor: '#5C6BC0', fillOpacity: 0.3 }];
  pctBadge.borderRadius = 8;
  const pbf = pctBadge.addFlexLayout();
  pbf.dir = 'row'; pbf.alignItems = 'center'; pbf.justifyContent = 'center';
  pbf.horizontalSizing = 'fix'; pbf.verticalSizing = 'fix';
  pctBadge.appendChild(storage.mkLabel(volPct + '%', 13, { color: '#C5CAE9', bold: true }));
  pctBadge.resize(48, 28);
  vol.appendChild(pctBadge);
  if (pctBadge.layoutChild) {
    pctBadge.layoutChild.horizontalSizing = 'fix';
    pctBadge.layoutChild.verticalSizing = 'fix';
  }

  vol.resize(328, 52);
  panel.appendChild(vol);
  if (vol.layoutChild) {
    vol.layoutChild.horizontalSizing = 'fill';
    vol.layoutChild.verticalSizing = 'fix';
  }

  panel.appendChild(storage.mkLabel('输出设备', 12, { color: '#8B909A' }));
  // OS-reported device names only (no role/location labels like「USB耳机」)
  const outputs = [
    { title: 'Realtek Audio', selected: true },
    { title: 'HDMI / DisplayPort', selected: false },
    { title: 'Generic USB Audio', selected: false },
    { title: 'WH-1000XM4', selected: false }
  ];
  for (const o of outputs) {
    const row = storage.mkSelectRow(o);
    row.resize(328, 44);
    panel.appendChild(row);
    if (row.layoutChild) {
      row.layoutChild.horizontalSizing = 'fill';
      row.layoutChild.verticalSizing = 'fix';
    }
  }
  panel.resize(storage.QS.w, 360);
  return panel;
};

storage.mkDisplayDetail = function() {
  const panel = storage.mkDetailShell({ key: 'display', title: '画面', iconKind: 'display' });

  const scale = storage.mkQualityScale();
  panel.appendChild(scale);
  if (scale.layoutChild) scale.layoutChild.horizontalSizing = 'fill';

  const res = storage.mkDropdown({ label: '分辨率', value: '1920 × 1080' });
  panel.appendChild(res);
  if (res.layoutChild) { res.layoutChild.horizontalSizing = 'fill'; res.layoutChild.verticalSizing = 'fix'; }

  const zoom = storage.mkDropdown({ label: '缩放', value: '100%' });
  panel.appendChild(zoom);
  if (zoom.layoutChild) { zoom.layoutChild.horizontalSizing = 'fill'; zoom.layoutChild.verticalSizing = 'fix'; }

  panel.resize(storage.QS.w, 320);
  return panel;
};

storage.mkLoadDetail = function({ showDisk = true } = {}) {
  const panel = storage.mkDetailShell({ key: 'load', title: '负载', iconKind: 'load' });

  // Ring glance row
  const rings = penpot.createBoard();
  rings.name = '环形概览';
  rings.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.05 }];
  rings.borderRadius = 14;
  const rf = rings.addFlexLayout();
  rf.dir = 'row';
  rf.columnGap = 8;
  rf.alignItems = 'center';
  rf.justifyContent = 'space-around';
  rf.topPadding = 14;
  rf.bottomPadding = 12;
  rf.leftPadding = 8;
  rf.rightPadding = 8;
  rf.horizontalSizing = 'fill';
  rf.verticalSizing = 'fix';

  const ringItems = [
    { label: 'CPU', pct: 18, color: '#81C784' },
    { label: '内存', pct: 64, color: '#FFD54F' },
    { label: '电源', pct: 78, color: '#64B5F6' }
  ];
  if (showDisk) ringItems.push({ label: '磁盘', pct: 41, color: '#B0BEC5' });

  for (const it of ringItems) {
    const ring = storage.mkRingProgress({
      pct: it.pct,
      size: showDisk ? 64 : 72,
      color: it.color,
      label: it.label
    });
    rings.appendChild(ring);
    if (ring.layoutChild) {
      ring.layoutChild.horizontalSizing = 'fill';
      ring.layoutChild.verticalSizing = 'fix';
    }
  }
  rings.resize(328, showDisk ? 110 : 118);
  panel.appendChild(rings);
  if (rings.layoutChild) { rings.layoutChild.horizontalSizing = 'fill'; rings.layoutChild.verticalSizing = 'fix'; }

  // Detail card with bars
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

  detail.appendChild(storage.mkMeterRow({ title: '处理器负载', pct: 18, color: '#81C784', detail: '4 核' }));
  detail.appendChild(storage.mkMeterRow({ title: '内存占用', pct: 64, color: '#FFD54F', detail: '2.1 / 3.3 GB' }));

  // temperature as thin meter-ish row (map 54°C ~ mid of comfort)
  const tempRow = penpot.createBoard();
  tempRow.name = '计量/温度';
  tempRow.fills = [];
  const tf = tempRow.addFlexLayout();
  tf.dir = 'column';
  tf.rowGap = 6;
  tf.alignItems = 'stretch';
  tf.horizontalSizing = 'fill';
  tf.verticalSizing = 'fix';
  const th = penpot.createBoard();
  th.fills = [];
  const thf = th.addFlexLayout();
  thf.dir = 'row';
  thf.alignItems = 'center';
  thf.justifyContent = 'space-between';
  thf.horizontalSizing = 'fill';
  th.appendChild(storage.mkLabel('SoC 温度', 13, { color: '#E8EAED', bold: true }));
  th.appendChild(storage.mkLabel('54°C', 12, { color: '#81C784', bold: true }));
  th.resize(300, 18);
  tempRow.appendChild(th);
  if (th.layoutChild) { th.layoutChild.horizontalSizing = 'fill'; th.layoutChild.verticalSizing = 'fix'; }
  // map 30–90°C → 0–100 for bar feel
  const tempBar = storage.mkUsageBar({ pct: Math.round(((54 - 30) / 60) * 100), width: 300, color: '#81C784', name: '温度条' });
  tempBar.resize(300, 10);
  tempBar.borderRadius = 5;
  tempRow.appendChild(tempBar);
  if (tempBar.layoutChild) tempBar.layoutChild.horizontalSizing = 'fill';
  tempRow.resize(328, 36);
  detail.appendChild(tempRow);
  if (tempRow.layoutChild) { tempRow.layoutChild.horizontalSizing = 'fill'; tempRow.layoutChild.verticalSizing = 'fix'; }

  if (showDisk) {
    detail.appendChild(storage.mkMeterRow({ title: '本地存储', pct: 41, color: '#B0BEC5', detail: '6.2 / 15 GB' }));
  }

  // power section
  const powerHead = penpot.createBoard();
  powerHead.name = '电源头';
  powerHead.fills = [];
  const phf = powerHead.addFlexLayout();
  phf.dir = 'row';
  phf.alignItems = 'center';
  phf.justifyContent = 'space-between';
  phf.horizontalSizing = 'fill';
  phf.verticalSizing = 'fix';
  const pLeft = penpot.createBoard();
  pLeft.fills = [];
  const plf = pLeft.addFlexLayout();
  plf.dir = 'row';
  plf.alignItems = 'center';
  plf.columnGap = 8;
  const pIc = storage.mkIcon('power', '#E8EAED', 16);
  pLeft.appendChild(pIc);
  if (pIc.layoutChild) { pIc.layoutChild.horizontalSizing = 'fix'; pIc.layoutChild.verticalSizing = 'fix'; }
  pLeft.appendChild(storage.mkLabel('电源', 13, { color: '#E8EAED', bold: true }));
  powerHead.appendChild(pLeft);
  powerHead.appendChild(storage.mkStatusChip({ text: '充电中', color: '#81C784', iconKind: 'power' }));
  powerHead.resize(300, 28);
  detail.appendChild(powerHead);
  if (powerHead.layoutChild) { powerHead.layoutChild.horizontalSizing = 'fill'; powerHead.layoutChild.verticalSizing = 'fix'; }

  detail.appendChild(storage.mkMeterRow({ title: '电量', pct: 78, color: '#64B5F6', detail: '约 3 小时 20 分' }));

  // policy status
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

  const detailH = showDisk ? 340 : 300;
  detail.resize(328, detailH);
  panel.appendChild(detail);
  if (detail.layoutChild) { detail.layoutChild.horizontalSizing = 'fill'; detail.layoutChild.verticalSizing = 'fix'; }

  panel.resize(storage.QS.w, showDisk ? 560 : 520);
  return panel;
};

// QS load tile: mini bars under values for denser perception
storage.mkLoadMetricCell = function({ label, value, color = '#E8EAED', pct }) {
  const cell = penpot.createBoard();
  cell.name = '指标/' + label;
  cell.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.08 }];
  cell.borderRadius = 10;
  const flex = cell.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 5;
  flex.alignItems = 'center';
  flex.justifyContent = 'center';
  flex.topPadding = 8;
  flex.bottomPadding = 8;
  flex.leftPadding = 6;
  flex.rightPadding = 6;
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fill';

  cell.appendChild(storage.mkLabel(value, 15, { color, bold: true }));
  cell.appendChild(storage.mkLabel(label, 11, { color: '#9AA0A6' }));

  if (pct != null) {
    const bar = storage.mkUsageBar({ pct, width: 48, color, name: label + '微条' });
    bar.resize(48, 4);
    bar.borderRadius = 2;
    cell.appendChild(bar);
    if (bar.layoutChild) {
      bar.layoutChild.horizontalSizing = 'fix';
      bar.layoutChild.verticalSizing = 'fix';
    }
  }

  cell.resize(66, 62);
  return cell;
};

storage.mkLoadTile = function({ showDisk = true } = {}) {
  const tile = penpot.createBoard();
  tile.name = '磁贴/load';
  tile.fills = [{ fillColor: '#2A313E', fillOpacity: 1 }];
  tile.strokes = [{ strokeColor: '#FFFFFF', strokeOpacity: 0.08, strokeWidth: 1, strokeAlignment: 'inner', strokeStyle: 'solid' }];
  tile.borderRadius = 14;

  const flex = tile.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 10;
  flex.alignItems = 'stretch';
  flex.topPadding = 12;
  flex.bottomPadding = 12;
  flex.leftPadding = 14;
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
  const ic = storage.mkIcon('load', '#F3F5F8', 22);
  left.appendChild(ic);
  if (ic.layoutChild) { ic.layoutChild.horizontalSizing = 'fix'; ic.layoutChild.verticalSizing = 'fix'; }
  left.appendChild(storage.mkLabel('负载', 16, { color: '#FFFFFF', bold: true }));
  head.appendChild(left);

  const right = penpot.createBoard();
  right.fills = [];
  const rf = right.addFlexLayout();
  rf.dir = 'row';
  rf.alignItems = 'center';
  rf.columnGap = 6;
  right.appendChild(storage.mkStatusChip({ text: '平衡', color: '#5C6BC0' }));
  right.appendChild(storage.mkLabel('›', 18, { color: '#8B93A1' }));
  head.appendChild(right);
  head.resize(320, 28);
  tile.appendChild(head);
  if (head.layoutChild) {
    head.layoutChild.horizontalSizing = 'fill';
    head.layoutChild.verticalSizing = 'fix';
  }

  const metrics = penpot.createBoard();
  metrics.name = '指标行';
  metrics.fills = [];
  const mf = metrics.addFlexLayout();
  mf.dir = 'row';
  mf.columnGap = 6;
  mf.alignItems = 'stretch';
  mf.horizontalSizing = 'fill';
  mf.verticalSizing = 'fill';

  const items = [
    { label: 'CPU', value: '18%', color: '#81C784', pct: 18 },
    { label: '温度', value: '54°', color: '#81C784', pct: 40 },
    { label: '内存', value: '64%', color: '#FFD54F', pct: 64 },
    { label: '电源', value: '78%', color: '#64B5F6', pct: 78 }
  ];
  if (showDisk) items.push({ label: '磁盘', value: '41%', color: '#B0BEC5', pct: 41 });

  for (const it of items) {
    const c = storage.mkLoadMetricCell(it);
    metrics.appendChild(c);
    if (c.layoutChild) {
      c.layoutChild.horizontalSizing = 'fill';
      c.layoutChild.verticalSizing = 'fill';
    }
  }
  metrics.resize(320, 62);
  tile.appendChild(metrics);
  if (metrics.layoutChild) {
    metrics.layoutChild.horizontalSizing = 'fill';
    metrics.layoutChild.verticalSizing = 'fill';
  }

  tile.resize(storage.QS.w - storage.QS.pad * 2, 120);
  return tile;
};

// bump QS grid height for taller load tile
storage.mkQuickSettings = function({ name = '快捷设置', preset = 'healthy' } = {}) {
  const isWarn = preset === 'warnNet';
  const netOn = !isWarn;
  const btOn = true;
  const loadH = 120;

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
  header.appendChild(storage.mkLabel('本机状态', 18, { color: '#FFFFFF', bold: true }));
  header.resize(storage.QS.w - storage.QS.pad * 2, 28);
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
    const rf = row.addFlexLayout();
    rf.dir = 'row';
    rf.columnGap = storage.QS.tileGap;
    rf.alignItems = 'stretch';
    rf.horizontalSizing = 'fill';
    rf.verticalSizing = 'fix';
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

  const loadTile = storage.mkLoadTile({ showDisk: true });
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
  const oskIc = storage.mkIcon('osk', '#F3F5F8', 24);
  oskLeft.appendChild(oskIc);
  if (oskIc.layoutChild) { oskIc.layoutChild.horizontalSizing = 'fix'; oskIc.layoutChild.verticalSizing = 'fix'; }
  oskLeft.appendChild(storage.mkLabel('屏幕键盘', 16, { color: '#FFFFFF', bold: true }));
  oskRow.appendChild(oskLeft);
  const oskSw = storage.mkSwitch({ on: false, name: '屏幕键盘 Switch' });
  oskRow.appendChild(oskSw);
  if (oskSw.layoutChild) { oskSw.layoutChild.horizontalSizing = 'fix'; oskSw.layoutChild.verticalSizing = 'fix'; }
  oskRow.resize(storage.QS.w - storage.QS.pad * 2, 50);
  panel.appendChild(oskRow);
  if (oskRow.layoutChild) { oskRow.layoutChild.horizontalSizing = 'fill'; oskRow.layoutChild.verticalSizing = 'fix'; }

  const h = storage.QS.pad * 2 + 28 + 12 + gridH + 12 + 50;
  panel.resize(storage.QS.w, h);
  return panel;
};

return {
  ok: true,
  hasRing: typeof storage.mkRingProgress,
  hasDropdown: typeof storage.mkDropdown,
  hasMeter: typeof storage.mkMeterRow
};
