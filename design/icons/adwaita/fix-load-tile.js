// Dense load tile: horizontal metric chips; force font sizing

storage.mkLoadMetricCell = function({ label, value, color = '#E8EAED' }) {
  const cell = penpot.createBoard();
  cell.name = '指标/' + label;
  cell.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.08 }];
  cell.borderRadius = 10;
  const flex = cell.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 4;
  flex.alignItems = 'center';
  flex.justifyContent = 'center';
  flex.topPadding = 10;
  flex.bottomPadding = 10;
  flex.leftPadding = 6;
  flex.rightPadding = 6;
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fill';

  const v = storage.mkLabel(value, 16, { color, bold: true });
  cell.appendChild(v);
  const l = storage.mkLabel(label, 11, { color: '#9AA0A6' });
  cell.appendChild(l);
  cell.resize(66, 56);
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
  lf.horizontalSizing = 'auto';
  lf.verticalSizing = 'fix';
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
  rf.columnGap = 4;
  right.appendChild(storage.mkLabel('正常', 13, { color: '#81C784', bold: true }));
  right.appendChild(storage.mkLabel('›', 18, { color: '#8B93A1' }));
  head.appendChild(right);
  head.resize(320, 24);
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
    { label: 'CPU', value: '18%', color: '#81C784' },
    { label: '温度', value: '54°', color: '#E8EAED' },
    { label: '内存', value: '64%', color: '#FFD54F' },
    { label: '电源', value: '78%', color: '#C5CAE9' }
  ];
  if (showDisk) items.push({ label: '磁盘', value: '41%', color: '#B0BEC5' });

  for (const it of items) {
    const c = storage.mkLoadMetricCell(it);
    metrics.appendChild(c);
    if (c.layoutChild) {
      c.layoutChild.horizontalSizing = 'fill';
      c.layoutChild.verticalSizing = 'fill';
    }
  }
  metrics.resize(320, 56);
  tile.appendChild(metrics);
  if (metrics.layoutChild) {
    metrics.layoutChild.horizontalSizing = 'fill';
    metrics.layoutChild.verticalSizing = 'fill';
  }

  tile.resize(storage.QS.w - storage.QS.pad * 2, 112);
  return tile;
};

// denser load detail — CPU/内存/电源 + optional disk
storage.mkLoadDetail = function({ showDisk = true } = {}) {
  const panel = storage.mkDetailShell({ key: 'load', title: '负载', iconKind: 'load' });

  const chips = storage.mkMetricChips([
    { label: 'CPU', value: '18%', color: '#81C784' },
    { label: '内存', value: '64%', color: '#FFD54F' },
    { label: '电源', value: '78%', color: '#C5CAE9' }
  ]);
  panel.appendChild(chips);
  if (chips.layoutChild) chips.layoutChild.horizontalSizing = 'fill';

  const cpu = storage.mkInfoCard({
    title: '处理器',
    iconKind: 'computer',
    badge: '正常',
    badgeColor: '#81C784',
    rows: [
      { label: '整体负载', value: '18%' },
      { label: '温度', value: '54°C' }
    ]
  });
  panel.appendChild(cpu);
  if (cpu.layoutChild) { cpu.layoutChild.horizontalSizing = 'fill'; cpu.layoutChild.verticalSizing = 'fix'; }

  const mem = storage.mkInfoCard({
    title: '内存',
    iconKind: 'card',
    badge: '64%',
    badgeColor: '#FFD54F',
    rows: [
      { label: '占用', value: '64%' },
      { label: '已用 / 总量', value: '2.1 / 3.3 GB' }
    ]
  });
  panel.appendChild(mem);
  if (mem.layoutChild) { mem.layoutChild.horizontalSizing = 'fill'; mem.layoutChild.verticalSizing = 'fix'; }

  const power = storage.mkInfoCard({
    title: '电源',
    iconKind: 'power',
    badge: '充电中',
    badgeColor: '#81C784',
    rows: [
      { label: '电量', value: '78%' },
      { label: '预计可用', value: '约 3 小时 20 分' },
      { label: '电源策略', value: '平衡' }
    ]
  });
  panel.appendChild(power);
  if (power.layoutChild) { power.layoutChild.horizontalSizing = 'fill'; power.layoutChild.verticalSizing = 'fix'; }

  if (showDisk) {
    const disk = storage.mkInfoCard({
      title: '本地存储',
      iconKind: 'disk',
      badge: '可选',
      badgeColor: '#9AA0A6',
      rows: [
        { label: '占用', value: '41%' },
        { label: '已用 / 总量', value: '6.2 / 15 GB' }
      ]
    });
    panel.appendChild(disk);
    if (disk.layoutChild) { disk.layoutChild.horizontalSizing = 'fill'; disk.layoutChild.verticalSizing = 'fix'; }
  }

  panel.resize(storage.QS.w, showDisk ? 520 : 420);
  return panel;
};

storage.settleText = async function(root, ms = 80) {
  if (typeof storage.applyNoto === 'function') storage.applyNoto(root);
  await new Promise(r => setTimeout(r, ms));
  for (const t of penpotUtils.findShapes(s => s.type === 'text', root)) {
    try {
      t.growType = 'auto-width';
    } catch (e) {}
  }
  await new Promise(r => setTimeout(r, 40));
};

// wrap QS builder to use new load tile height in grid calc
storage.mkQuickSettings = function({ name = '快捷设置', preset = 'healthy' } = {}) {
  const isWarn = preset === 'warnNet';
  const netOn = !isWarn;
  const btOn = true;
  const loadH = 112;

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

return { ok: true, loadH: 112 };
