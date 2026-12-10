// 1) Power policy: 3-segment clickable
// 2) Load: bars only (no rings), no 画面
// 3) Display quality: 5 discrete segments

storage.mkSegmentedBar = function({
  segments = [],
  activeIndex = 0,
  width = 300,
  height = 40,
  name = '分段条',
  activeColor = '#5C6BC0',
  showLabels = true
} = {}) {
  const n = Math.max(1, segments.length);
  const wrap = penpot.createBoard();
  wrap.name = name;
  wrap.fills = [];
  const flex = wrap.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 8;
  flex.alignItems = 'stretch';
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  const track = penpot.createBoard();
  track.name = '分段轨道';
  track.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.08 }];
  track.borderRadius = 10;
  const tf = track.addFlexLayout();
  tf.dir = 'row';
  tf.columnGap = 3;
  tf.alignItems = 'stretch';
  tf.topPadding = 3;
  tf.bottomPadding = 3;
  tf.leftPadding = 3;
  tf.rightPadding = 3;
  tf.horizontalSizing = 'fill';
  tf.verticalSizing = 'fix';

  const segH = height - 6;
  for (let i = 0; i < n; i++) {
    const seg = penpot.createBoard();
    seg.name = '段/' + (segments[i].key || segments[i].label || i);
    const on = i === activeIndex;
    seg.fills = [{ fillColor: on ? activeColor : '#FFFFFF', fillOpacity: on ? 1 : 0.06 }];
    seg.borderRadius = 8;
    const sf = seg.addFlexLayout();
    sf.dir = 'row';
    sf.alignItems = 'center';
    sf.justifyContent = 'center';
    sf.horizontalSizing = 'fill';
    sf.verticalSizing = 'fill';
    if (showLabels) {
      seg.appendChild(storage.mkLabel(
        segments[i].label,
        13,
        { color: on ? '#FFFFFF' : '#9AA0A6', bold: on }
      ));
    }
    seg.resize(Math.floor((width - 6 - 3 * (n - 1)) / n), segH);
    track.appendChild(seg);
    if (seg.layoutChild) {
      seg.layoutChild.horizontalSizing = 'fill';
      seg.layoutChild.verticalSizing = 'fill';
    }
  }
  track.resize(width, height);
  wrap.appendChild(track);
  if (track.layoutChild) {
    track.layoutChild.horizontalSizing = 'fill';
    track.layoutChild.verticalSizing = 'fix';
  }

  wrap.resize(width, height);
  return wrap;
};

storage.mkFiveStepScale = function({ activeIndex = 2, width = 300 } = {}) {
  // 5 discrete steps: 0 高质量 … 4 性能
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

  // 5 clickable ticks/segments
  const steps = [
    { key: 'q5', label: '' },
    { key: 'q4', label: '' },
    { key: 'q3', label: '' },
    { key: 'q2', label: '' },
    { key: 'q1', label: '' }
  ];
  const bar = storage.mkSegmentedBar({
    segments: steps,
    activeIndex,
    width,
    height: 28,
    name: '五段档位',
    activeColor: '#5C6BC0',
    showLabels: false
  });
  wrap.appendChild(bar);
  if (bar.layoutChild) { bar.layoutChild.horizontalSizing = 'fill'; bar.layoutChild.verticalSizing = 'fix'; }

  // step dots legend under (1–5)
  const dots = penpot.createBoard();
  dots.name = '档位序号';
  dots.fills = [];
  const df = dots.addFlexLayout();
  df.dir = 'row';
  df.alignItems = 'center';
  df.justifyContent = 'space-between';
  df.horizontalSizing = 'fill';
  df.verticalSizing = 'fix';
  for (let i = 1; i <= 5; i++) {
    const on = i - 1 === activeIndex;
    dots.appendChild(storage.mkLabel(String(i), 11, { color: on ? '#C5CAE9' : '#6B7280', bold: on }));
  }
  dots.resize(width, 16);
  wrap.appendChild(dots);
  if (dots.layoutChild) { dots.layoutChild.horizontalSizing = 'fill'; dots.layoutChild.verticalSizing = 'fix'; }

  wrap.resize(width + 28, 100);
  return wrap;
};

storage.mkQualityScale = function() {
  // middle step (index 2) = 平衡
  return storage.mkFiveStepScale({ activeIndex: 2, width: 300 });
};

storage.mkPowerPolicyControl = function({ activeIndex = 1, width = 300 } = {}) {
  const wrap = penpot.createBoard();
  wrap.name = '电源策略';
  wrap.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.06 }];
  wrap.borderRadius = 12;
  const flex = wrap.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 10;
  flex.alignItems = 'stretch';
  flex.topPadding = 12;
  flex.bottomPadding = 12;
  flex.leftPadding = 14;
  flex.rightPadding = 14;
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

  wrap.resize(width + 28, 90);
  return wrap;
};

storage.mkLoadDetail = function({ showDisk = true } = {}) {
  const panel = storage.mkDetailShell({ key: 'load', title: '负载', iconKind: 'load' });

  const detail = penpot.createBoard();
  detail.name = '卡片/明细';
  detail.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.06 }];
  detail.borderRadius = 12;
  const df = detail.addFlexLayout();
  df.dir = 'column';
  df.rowGap = 14;
  df.alignItems = 'stretch';
  df.topPadding = 14;
  df.bottomPadding = 14;
  df.leftPadding = 14;
  df.rightPadding = 14;
  df.horizontalSizing = 'fill';
  df.verticalSizing = 'fix';

  // All as progress bars — no rings, no 画面
  detail.appendChild(storage.mkMeterRow({ title: '处理器', pct: 18, color: '#81C784', detail: '18% · 4 核' }));
  detail.appendChild(storage.mkMeterRow({ title: '温度', pct: 40, color: '#81C784', detail: '54°C' }));
  detail.appendChild(storage.mkMeterRow({ title: '内存', pct: 64, color: '#FFD54F', detail: '2.1 / 3.3 GB' }));
  detail.appendChild(storage.mkMeterRow({ title: '电源', pct: 78, color: '#64B5F6', detail: '78% · 约 3 小时 20 分' }));
  if (showDisk) {
    detail.appendChild(storage.mkMeterRow({ title: '磁盘', pct: 41, color: '#B0BEC5', detail: '6.2 / 15 GB' }));
  }

  const policy = storage.mkPowerPolicyControl({ activeIndex: 1, width: 300 });
  detail.appendChild(policy);
  if (policy.layoutChild) { policy.layoutChild.horizontalSizing = 'fill'; policy.layoutChild.verticalSizing = 'fix'; }

  const rows = showDisk ? 5 : 4;
  detail.resize(328, 14 + rows * 50 + 90 + 14 + (rows - 1) * 4);
  panel.appendChild(detail);
  if (detail.layoutChild) { detail.layoutChild.horizontalSizing = 'fill'; detail.layoutChild.verticalSizing = 'fix'; }

  panel.resize(storage.QS.w, showDisk ? 460 : 410);
  return panel;
};

// QS load tile: compact bars instead of rings
storage.mkLoadTile = function({ showDisk = false } = {}) {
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

  const mkMini = (title, pct, color, detail) => {
    const row = penpot.createBoard();
    row.name = '微条/' + title;
    row.fills = [];
    const rf = row.addFlexLayout();
    rf.dir = 'column';
    rf.rowGap = 4;
    rf.alignItems = 'stretch';
    rf.horizontalSizing = 'fill';
    rf.verticalSizing = 'fix';
    const h = penpot.createBoard();
    h.fills = [];
    const hf2 = h.addFlexLayout();
    hf2.dir = 'row';
    hf2.alignItems = 'center';
    hf2.justifyContent = 'space-between';
    hf2.horizontalSizing = 'fill';
    h.appendChild(storage.mkLabel(title, 12, { color: '#C0C4CC', bold: true }));
    h.appendChild(storage.mkLabel(detail, 12, { color, bold: true }));
    h.resize(300, 16);
    row.appendChild(h);
    if (h.layoutChild) { h.layoutChild.horizontalSizing = 'fill'; h.layoutChild.verticalSizing = 'fix'; }
    const bar = storage.mkUsageBar({ pct, width: 300, color, name: title + '条' });
    bar.resize(300, 6);
    bar.borderRadius = 3;
    row.appendChild(bar);
    if (bar.layoutChild) bar.layoutChild.horizontalSizing = 'fill';
    row.resize(320, 28);
    return row;
  };

  const metrics = [
    mkMini('处理器', 18, '#81C784', '18%'),
    mkMini('内存', 64, '#FFD54F', '64%'),
    mkMini('电源', 78, '#64B5F6', '78%')
  ];
  if (showDisk) metrics.push(mkMini('磁盘', 41, '#B0BEC5', '41%'));

  for (const m of metrics) {
    tile.appendChild(m);
    if (m.layoutChild) { m.layoutChild.horizontalSizing = 'fill'; m.layoutChild.verticalSizing = 'fix'; }
  }

  // compact 3-seg policy
  const pol = storage.mkSegmentedBar({
    segments: [
      { key: 'eco', label: '节能' },
      { key: 'bal', label: '平衡' },
      { key: 'perf', label: '性能' }
    ],
    activeIndex: 1,
    width: 320,
    height: 34,
    name: '策略三段',
    activeColor: '#5C6BC0',
    showLabels: true
  });
  tile.appendChild(pol);
  if (pol.layoutChild) { pol.layoutChild.horizontalSizing = 'fill'; pol.layoutChild.verticalSizing = 'fix'; }

  const h = 12 + 26 + 8 + metrics.length * 28 + (metrics.length - 1) * 8 + 8 + 34 + 12;
  tile.resize(storage.QS.w - storage.QS.pad * 2, h);
  return tile;
};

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

  panel.resize(storage.QS.w, 300);
  return panel;
};

// Patch QS builder load height dynamically (already wrapped possibly)
storage.mkQuickSettings = function({ name = '快捷设置', preset = 'healthy' } = {}) {
  const isWarn = preset === 'warnNet';
  const netOn = !isWarn;
  const btOn = true;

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

  const loadTile = storage.mkLoadTile({ showDisk: false });
  grid.appendChild(loadTile);
  if (loadTile.layoutChild) {
    loadTile.layoutChild.horizontalSizing = 'fill';
    loadTile.layoutChild.verticalSizing = 'fix';
  }

  const loadH = Math.round(loadTile.height);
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

return {
  ok: true,
  hasSeg: typeof storage.mkSegmentedBar,
  hasFive: typeof storage.mkFiveStepScale,
  hasPolicy: typeof storage.mkPowerPolicyControl
};
