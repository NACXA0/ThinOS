// 1) Adwaita symbolic icons already in storage.mkIcon
// 2) Audio outputs: name only
// 3) Load detail: complete metrics panel

storage.mkUsageBar = function({ pct, width = 300, color = '#5C6BC0', name = '用量条' }) {
  const track = penpot.createBoard();
  track.name = name;
  track.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.1 }];
  track.borderRadius = 4;
  track.resize(width, 8);
  const fill = penpot.createRectangle();
  fill.name = '填充';
  fill.fills = [{ fillColor: color, fillOpacity: 1 }];
  fill.borderRadius = 4;
  const w = Math.max(4, Math.round(width * Math.min(100, Math.max(0, pct)) / 100));
  fill.resize(w, 8);
  track.appendChild(fill);
  penpotUtils.setParentXY(fill, 0, 0);
  return track;
};

storage.mkLoadDetail = function() {
  const panel = storage.mkDetailShell({ key: 'load', title: '负载', iconKind: 'load' });

  const chips = storage.mkMetricChips([
    { label: 'CPU', value: '18%', color: '#81C784' },
    { label: '内存', value: '64%', color: '#FFD54F' },
    { label: '磁盘', value: '41%', color: '#C5CAE9' }
  ]);
  panel.appendChild(chips);
  if (chips.layoutChild) chips.layoutChild.horizontalSizing = 'fill';

  const makeMeterCard = ({ name, title, iconKind, pct, color, rows }) => {
    const card = penpot.createBoard();
    card.name = '卡片/' + name;
    card.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.06 }];
    card.borderRadius = 12;
    const flex = card.addFlexLayout();
    flex.dir = 'column'; flex.rowGap = 10; flex.alignItems = 'stretch';
    flex.topPadding = 12; flex.bottomPadding = 12; flex.leftPadding = 14; flex.rightPadding = 14;
    flex.horizontalSizing = 'fill'; flex.verticalSizing = 'fix';

    const head = penpot.createBoard();
    head.fills = [];
    const hf = head.addFlexLayout();
    hf.dir = 'row'; hf.alignItems = 'center'; hf.justifyContent = 'space-between';
    hf.horizontalSizing = 'fill'; hf.verticalSizing = 'fix';
    const left = penpot.createBoard(); left.fills = [];
    const lf = left.addFlexLayout();
    lf.dir = 'row'; lf.alignItems = 'center'; lf.columnGap = 8;
    lf.horizontalSizing = 'auto'; lf.verticalSizing = 'fix';
    const ic = storage.mkIcon(iconKind, '#E8EAED', 18);
    left.appendChild(ic);
    if (ic.layoutChild) { ic.layoutChild.horizontalSizing = 'fix'; ic.layoutChild.verticalSizing = 'fix'; }
    left.appendChild(storage.mkLabel(title, 14, { color: '#E8EAED', bold: true }));
    head.appendChild(left);
    head.appendChild(storage.mkLabel(pct + '%', 14, { color, bold: true }));
    head.resize(300, 24);
    card.appendChild(head);
    if (head.layoutChild) { head.layoutChild.horizontalSizing = 'fill'; head.layoutChild.verticalSizing = 'fix'; }

    const bar = storage.mkUsageBar({ pct, color, name: name + '条' });
    card.appendChild(bar);
    if (bar.layoutChild) bar.layoutChild.horizontalSizing = 'fill';

    for (const r of rows) {
      const kv = storage.mkInfoKV(r);
      card.appendChild(kv);
      if (kv.layoutChild) { kv.layoutChild.horizontalSizing = 'fill'; kv.layoutChild.verticalSizing = 'fix'; }
    }
    card.resize(328, 148);
    return card;
  };

  const cpuCard = makeMeterCard({
    name: 'CPU', title: '处理器', iconKind: 'computer', pct: 18, color: '#81C784',
    rows: [
      { label: '平均负载', value: '0.42 / 0.38 / 0.31' },
      { label: '逻辑核心', value: '4' },
      { label: '频率', value: '2.4 GHz' }
    ]
  });
  panel.appendChild(cpuCard);
  if (cpuCard.layoutChild) { cpuCard.layoutChild.horizontalSizing = 'fill'; cpuCard.layoutChild.verticalSizing = 'fix'; }

  const memCard = makeMeterCard({
    name: '内存', title: '内存', iconKind: 'card', pct: 64, color: '#FFD54F',
    rows: [
      { label: '已用 / 总量', value: '2.1 / 3.3 GB' },
      { label: '可用', value: '1.2 GB' },
      { label: '交换分区', value: '未启用' }
    ]
  });
  panel.appendChild(memCard);
  if (memCard.layoutChild) { memCard.layoutChild.horizontalSizing = 'fill'; memCard.layoutChild.verticalSizing = 'fix'; }

  const disk = storage.mkInfoCard({
    title: '本地存储',
    iconKind: 'disk',
    badge: '正常',
    badgeColor: '#81C784',
    rows: [
      { label: '已用 / 总量', value: '6.2 / 15 GB' },
      { label: '可用', value: '8.8 GB' },
      { label: '读写', value: '12 / 4 MB/s' }
    ]
  });
  panel.appendChild(disk);
  if (disk.layoutChild) { disk.layoutChild.horizontalSizing = 'fill'; disk.layoutChild.verticalSizing = 'fix'; }

  const therm = storage.mkInfoCard({
    title: '温度与会话',
    iconKind: 'load',
    badge: '正常',
    badgeColor: '#81C784',
    rows: [
      { label: 'SoC 温度', value: '54°C' },
      { label: '活动进程', value: '86' },
      { label: '会话时长', value: '1 小时 24 分' },
      { label: '刷新间隔', value: '静止 5 秒 · 展开 1 秒' }
    ]
  });
  panel.appendChild(therm);
  if (therm.layoutChild) { therm.layoutChild.horizontalSizing = 'fill'; therm.layoutChild.verticalSizing = 'fix'; }

  panel.resize(storage.QS.w, 720);
  return panel;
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
  const outputs = [
    { title: '内置扬声器', selected: true },
    { title: 'HDMI 音频', selected: false },
    { title: 'USB 耳机', selected: false },
    { title: 'Sony WH-1000XM', selected: false }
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
  panel.resize(storage.QS.w, 340);
  return panel;
};

// keep power via generic rows; load uses dedicated builder
storage.DETAIL_SPECS = {
  power: {
    title: '电源',
    iconKind: 'power',
    rows: [
      { title: '电池电量', subtitle: '78% · 健康良好', trailing: '充电中' },
      { title: '预计可用', subtitle: '约 3 小时 20 分', trailing: '' },
      { title: '电源策略', subtitle: '平衡（登录前可改）', trailing: '›' },
      { title: '低电量警告', subtitle: '低于 20% 时提示', trailing: '开' }
    ]
  }
};

storage.installStatusChrome = async function(pageName, preset, { readonly = false } = {}) {
  await penpot.openPage(penpotUtils.getPageByName(pageName));
  const screen = penpotUtils.findShapeById(storage.screenIds[pageName]);

  const isStatusChrome = (n) => {
    const compact = (n || '').replace(/\s+/g, '');
    return compact.includes('状态带') ||
      compact.startsWith('快捷设置') ||
      compact.startsWith('设置/') ||
      compact.startsWith('屏幕键盘') ||
      compact.startsWith('展开');
  };
  for (const child of [...(screen.children || [])]) {
    if (isStatusChrome(child.name)) {
      try { child.remove(); } catch (e) {}
    }
  }

  const data = storage.STRIP_DATA[preset] || storage.STRIP_DATA.healthy;
  const strip = await storage.mkStatusStrip(data.compact, { name: '状态带', readonly });
  screen.appendChild(strip);
  penpotUtils.setParentXY(strip, Math.round(1920 - strip.width - 20), 16);
  strip.bringToFront();

  if (readonly) {
    return { page: pageName, readonly: true, stripW: Math.round(strip.width) };
  }

  const qs = storage.mkQuickSettings({ name: '快捷设置', preset });
  screen.appendChild(qs);
  penpotUtils.setParentXY(qs, Math.round(1920 - qs.width - 20), 72);
  qs.hidden = true;

  const details = {};
  details.bt = storage.mkBtDetail();
  details.audio = storage.mkAudioDetail();
  details.display = storage.mkDisplayDetail();
  details.net = storage.mkNetDetail({ preset });
  details.load = storage.mkLoadDetail();
  for (const [key, spec] of Object.entries(storage.DETAIL_SPECS || {})) {
    details[key] = storage.mkQsDetail({
      key,
      title: spec.title,
      rows: spec.rows,
      iconKind: spec.iconKind
    });
  }

  for (const d of Object.values(details)) {
    screen.appendChild(d);
    penpotUtils.setParentXY(d, Math.round(1920 - d.width - 20), 72);
    d.hidden = true;
  }

  const openQs = {
    type: 'open-overlay',
    destination: qs,
    relativeTo: strip,
    position: 'bottom-left',
    closeWhenClickOutside: true,
    addBackgroundOverlay: true,
    animation: { type: 'dissolve', duration: 180, easing: 'ease-out' }
  };
  const targets = [strip, ...penpotUtils.findShapes(s => (s.name || '').replace(/\s+/g,'').startsWith('格'), strip)];
  for (const t of targets) {
    for (const i of [...(t.interactions || [])]) { try { t.removeInteraction(i); } catch (e) {} }
    t.addInteraction('click', openQs);
  }

  const tileWired = [];
  for (const tile of penpotUtils.findShapes(s => (s.name || '').replace(/\s+/g,'').startsWith('磁贴/'), qs)) {
    const key = (tile.name || '').split('/').pop().trim();
    const dest = details[key];
    if (!dest) continue;
    for (const i of [...(tile.interactions || [])]) { try { tile.removeInteraction(i); } catch (e) {} }
    tile.addInteraction('click', {
      type: 'open-overlay',
      destination: dest,
      relativeTo: qs,
      position: 'center',
      closeWhenClickOutside: true,
      addBackgroundOverlay: true,
      animation: { type: 'dissolve', duration: 160, easing: 'ease-out' }
    });
    tileWired.push(key);
    const back = penpotUtils.findShapes(s => (s.name || '') === '返回', dest)[0];
    if (back) {
      for (const i of [...(back.interactions || [])]) { try { back.removeInteraction(i); } catch (e) {} }
      back.addInteraction('click', {
        type: 'close-overlay',
        animation: { type: 'dissolve', duration: 140, easing: 'ease-out' }
      });
    }
  }

  return { page: pageName, stripW: Math.round(strip.width), keys: Object.keys(details), tiles: tileWired };
};

return {
  ok: true,
  audio: typeof storage.mkAudioDetail,
  load: typeof storage.mkLoadDetail,
  install: typeof storage.installStatusChrome
};
