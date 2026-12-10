// Fix: orphans top-left, lock layout, splash rotating status, Ubuntu-style power popover

storage.cleanPageOrphans = async function(pageName) {
  const page = penpotUtils.getPageByName(pageName);
  if (!page) return { page: pageName, missing: true };
  await penpot.openPage(page);
  const screenId = storage.screenIds && storage.screenIds[pageName];
  const keep = new Set();
  if (screenId) keep.add(screenId);
  // also keep any intentional secondary boards named 确认· or 流程
  let removed = 0;
  for (const child of [...(penpot.root.children || [])]) {
    if (keep.has(child.id)) continue;
    const n = (child.name || '');
    // keep confirmation companion boards on power page
    if (n.startsWith('确认 ·') || n.startsWith('确认/') || n === '流程说明') continue;
    try { child.remove(); removed++; } catch (e) {}
  }
  return { page: pageName, removed };
};

storage.mkSimpleField = function({ label, value, width = 344 }) {
  const field = penpot.createBoard();
  field.name = '字段/' + label;
  field.fills = [];
  const flex = field.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 6;
  flex.alignItems = 'stretch';
  flex.horizontalSizing = 'fill';
  flex.verticalSizing = 'fix';

  field.appendChild(storage.mkLabel(label, 13, { color: '#5F6368' }));

  const box = penpot.createBoard();
  box.name = '输入框';
  box.fills = [{ fillColor: '#F1F3F4', fillOpacity: 1 }];
  box.borderRadius = 10;
  const bf = box.addFlexLayout();
  bf.dir = 'row';
  bf.alignItems = 'center';
  bf.topPadding = 12;
  bf.bottomPadding = 12;
  bf.leftPadding = 14;
  bf.rightPadding = 14;
  bf.horizontalSizing = 'fill';
  bf.verticalSizing = 'fix';
  box.appendChild(storage.mkLabel(value, 15, { color: '#202124' }));
  box.resize(width, 48);
  field.appendChild(box);
  if (box.layoutChild) {
    box.layoutChild.horizontalSizing = 'fill';
    box.layoutChild.verticalSizing = 'fix';
  }

  field.resize(width, 72);
  return field;
};

// Win/macOS lock: no card — large clock upper-center, unlock cluster lower-center
storage.mkLockClock = function() {
  const block = penpot.createBoard();
  block.name = '锁屏时钟';
  block.fills = [];
  const flex = block.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 8;
  flex.alignItems = 'center';
  flex.justifyContent = 'center';
  flex.horizontalSizing = 'auto';
  flex.verticalSizing = 'auto';

  const time = storage.mkLabel('14:32', 104, { color: '#FFFFFF', bold: true });
  time.name = '时间';
  time.align = 'center';
  block.appendChild(time);

  const date = storage.mkLabel('12 月 10 日 星期四', 20, { color: '#FFFFFF' });
  date.name = '日期';
  date.align = 'center';
  date.opacity = 0.9;
  block.appendChild(date);

  block.resize(700, 180);
  return block;
};

storage.mkLockUnlock = function({ error = false } = {}) {
  const block = penpot.createBoard();
  block.name = error ? '解锁区 · 错误' : '解锁区';
  block.fills = [];
  const flex = block.addFlexLayout();
  flex.dir = 'column';
  flex.rowGap = 16;
  flex.alignItems = 'center';
  flex.horizontalSizing = 'auto';
  flex.verticalSizing = 'auto';

  // username text only — no avatar; large name like Win/macOS
  const name = storage.mkLabel('用户', 36, { color: '#FFFFFF', bold: true });
  name.name = '用户名';
  name.align = 'center';
  name.opacity = 0.96;
  block.appendChild(name);

  const col = penpot.createBoard();
  col.name = '密码区';
  col.fills = [];
  const cf = col.addFlexLayout();
  cf.dir = 'column';
  cf.rowGap = 8;
  cf.alignItems = 'stretch';
  cf.horizontalSizing = 'auto';
  cf.verticalSizing = 'auto';

  const row = penpot.createBoard();
  row.name = '密码行';
  row.fills = [];
  const rf = row.addFlexLayout();
  rf.dir = 'row';
  rf.columnGap = 10;
  rf.alignItems = 'center';
  rf.justifyContent = 'center';
  rf.horizontalSizing = 'auto';
  rf.verticalSizing = 'auto';

  const field = penpot.createBoard();
  field.name = '密码框';
  field.fills = [{ fillColor: '#FFFFFF', fillOpacity: error ? 0.12 : 0.14 }];
  field.borderRadius = 8;
  field.strokes = [{
    strokeColor: error ? '#EF5350' : '#FFFFFF',
    strokeOpacity: error ? 0.95 : 0.35,
    strokeWidth: error ? 1.5 : 1
  }];
  const ff = field.addFlexLayout();
  ff.dir = 'row';
  ff.alignItems = 'center';
  ff.topPadding = 12;
  ff.bottomPadding = 12;
  ff.leftPadding = 16;
  ff.rightPadding = 16;
  ff.horizontalSizing = 'fix';
  ff.verticalSizing = 'fix';
  const ph = storage.mkLabel(error ? '••••••••' : '输入密码', 15, { color: '#FFFFFF' });
  ph.opacity = error ? 0.9 : 0.7;
  field.appendChild(ph);
  field.resize(280, 48);
  row.appendChild(field);

  const go = penpot.createBoard();
  go.name = '按钮/解锁';
  go.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.18 }];
  go.borderRadius = 24;
  const gf = go.addFlexLayout();
  gf.dir = 'row';
  gf.alignItems = 'center';
  gf.justifyContent = 'center';
  gf.horizontalSizing = 'fix';
  gf.verticalSizing = 'fix';
  go.appendChild(storage.mkLabel('→', 18, { color: '#FFFFFF', bold: true }));
  go.resize(48, 48);
  row.appendChild(go);
  col.appendChild(row);

  if (error) {
    const err = storage.mkLabel('密码不正确，请重试', 13, { color: '#FF8A80' });
    err.name = '错误提示';
    col.appendChild(err);
    if (err.layoutChild) {
      err.layoutChild.leftMargin = 4;
      err.layoutChild.horizontalSizing = 'fill';
    }
  }

  block.appendChild(col);
  block.name = error ? '解锁区 · 错误' : '解锁区';
  block.resize(380, error ? 140 : 110);
  return block;
};

storage.rebuildLockScreen = async function() {
  await penpot.openPage(penpotUtils.getPageByName('屏 · 锁屏'));
  await storage.cleanPageOrphans('屏 · 锁屏');
  const screen = penpotUtils.findShapeById(storage.screenIds['屏 · 锁屏']);

  for (const name of ['解锁卡片', '锁屏时钟', '解锁区']) {
    const old = penpotUtils.findShape(s => s.name === name, screen);
    if (old) try { old.remove(); } catch (e) {}
  }

  const clock = storage.mkLockClock();
  screen.appendChild(clock);
  // Win/macOS: large clock upper-center
  penpotUtils.setParentXY(clock, Math.round((1920 - 700) / 2), 150);

  const unlock = storage.mkLockUnlock();
  screen.appendChild(unlock);
  // unlock cluster mid (below clock, not bottom-glued)
  penpotUtils.setParentXY(unlock, Math.round((1920 - 360) / 2), 500);

  if (storage.settleText) {
    await storage.settleText(clock, 80);
    await storage.settleText(unlock, 80);
  }

  await storage.installStatusChrome('屏 · 锁屏', 'healthy');
  const screen2 = penpotUtils.findShapeById(storage.screenIds['屏 · 锁屏']);

  let clock2 = penpotUtils.findShape(s => s.name === '锁屏时钟', screen2);
  let unlock2 = penpotUtils.findShape(s => s.name === '解锁区', screen2);
  if (!clock2) {
    clock2 = storage.mkLockClock();
    screen2.appendChild(clock2);
    penpotUtils.setParentXY(clock2, Math.round((1920 - 700) / 2), 150);
  } else {
    penpotUtils.setParentXY(clock2, Math.round((1920 - clock2.width) / 2), 150);
  }
  if (!unlock2) {
    unlock2 = storage.mkLockUnlock();
    screen2.appendChild(unlock2);
    penpotUtils.setParentXY(unlock2, Math.round((1920 - 360) / 2), 500);
  } else {
    penpotUtils.setParentXY(unlock2, Math.round((1920 - unlock2.width) / 2), 500);
  }

  let pb = penpotUtils.findShape(s => s.name === '电源按钮', screen2);
  if (!pb) {
    pb = storage.mkPowerButton();
    screen2.appendChild(pb);
    penpotUtils.setParentXY(pb, 1808, 1012);
  }

  clock2.bringToFront();
  unlock2.bringToFront();

  // hide QS detail panels so lock reads like OS lock wallpaper
  for (const n of ['快捷设置', '设置 / bt', '设置 / audio', '设置 / display', '设置 / net', '设置 / load']) {
    const pan = penpotUtils.findShape(s => s.name === n, screen2);
    if (pan) pan.hidden = true;
  }

  return {
    ok: true,
    clock: { x: Math.round(clock2.x), y: Math.round(clock2.y) },
    unlock: { x: Math.round(unlock2.x), y: Math.round(unlock2.y) }
  };
};

// Lucide power path used for shutdown / power button icon (register via createShapeFromSvg)
storage.LUCIDE_POWER_SVG = `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#f1f3f4" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M12 2v10"/><path d="M18.4 6.6a9 9 0 1 1-12.77.04"/></svg>`;

storage.mkPowerButton = function() {
  const btn = penpot.createBoard();
  btn.name = '电源按钮';
  btn.fills = [{ fillColor: '#E53935', fillOpacity: 1 }];
  btn.borderRadius = 14;
  const flex = btn.addFlexLayout();
  flex.dir = 'row';
  flex.columnGap = 10;
  flex.alignItems = 'center';
  flex.justifyContent = 'center';
  flex.topPadding = 12;
  flex.bottomPadding = 12;
  flex.leftPadding = 16;
  flex.rightPadding = 18;
  flex.horizontalSizing = 'auto';
  flex.verticalSizing = 'fix';
  btn.appendChild(storage.mkIcon('shutdown', '#FFFFFF', 22));
  btn.appendChild(storage.mkLabel('电源', 15, { color: '#FFFFFF', bold: true }));
  btn.resize(120, 48);
  return btn;
};

storage.mkPowerMenuItem = function(title, iconKind, { danger = false } = {}) {
  const row = penpot.createBoard();
  row.name = '项/' + title;
  row.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0 }];
  row.borderRadius = 12;
  const rf = row.addFlexLayout();
  rf.dir = 'row';
  rf.columnGap = 16;
  rf.alignItems = 'center';
  rf.justifyContent = 'start';
  rf.topPadding = 16;
  rf.bottomPadding = 16;
  rf.leftPadding = 16;
  rf.rightPadding = 18;
  rf.horizontalSizing = 'fill';
  rf.verticalSizing = 'fix';
  const color = danger ? '#FF8A80' : '#F1F3F4';
  const ic = storage.mkIcon(iconKind, color, 24);
  row.appendChild(ic);
  if (ic.layoutChild) {
    ic.layoutChild.horizontalSizing = 'fix';
    ic.layoutChild.verticalSizing = 'fix';
  }
  const lab = storage.mkLabel(title, 18, { color, bold: false });
  row.appendChild(lab);
  if (lab.layoutChild) lab.layoutChild.horizontalSizing = 'fill';
  row.resize(340, 58);
  return row;
};

storage.mkPowerPopover = function(loggedIn) {
  const pop = penpot.createBoard();
  pop.name = loggedIn ? '电源菜单 / Popover · 已登录' : '电源菜单 / Popover · 未登录';
  pop.fills = [{ fillColor: '#2A313E', fillOpacity: 0.98 }];
  pop.strokes = [{ strokeColor: '#FFFFFF', strokeOpacity: 0.1, strokeWidth: 1, strokeAlignment: 'inner', strokeStyle: 'solid' }];
  pop.borderRadius = 16;
  pop.shadows = [{
    style: 'drop-shadow',
    color: { color: '#000000', opacity: 0.45 },
    offsetX: 0, offsetY: 12, blur: 32, spread: 0
  }];
  const pf = pop.addFlexLayout();
  pf.dir = 'column';
  pf.rowGap = 4;
  pf.alignItems = 'stretch';
  pf.topPadding = 12;
  pf.bottomPadding = 12;
  pf.leftPadding = 12;
  pf.rightPadding = 12;
  pf.horizontalSizing = 'fix';
  pf.verticalSizing = 'auto';

  if (loggedIn) {
    pop.appendChild(storage.mkPowerMenuItem('锁定', 'lock'));
    pop.appendChild(storage.mkPowerMenuItem('注销', 'logout'));
    const sep = penpot.createBoard();
    sep.name = '分隔';
    sep.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.12 }];
    sep.resize(316, 1);
    pop.appendChild(sep);
    if (sep.layoutChild) {
      sep.layoutChild.horizontalSizing = 'fill';
      sep.layoutChild.topMargin = 6;
      sep.layoutChild.bottomMargin = 6;
    }
  }
  pop.appendChild(storage.mkPowerMenuItem('重启', 'restart'));
  pop.appendChild(storage.mkPowerMenuItem('关机', 'shutdown', { danger: true }));
  pop.resize(364, loggedIn ? 310 : 154);
  return pop;
};

storage.mkShutdownVdiDialog = function() {
  const dlg = penpot.createBoard();
  dlg.name = '确认 · 关机（含 VDI）';
  dlg.fills = [{ fillColor: '#1A1F28', fillOpacity: 1 }];
  dlg.borderRadius = 16;
  dlg.shadows = [{
    style: 'drop-shadow',
    color: { color: '#000000', opacity: 0.5 },
    offsetX: 0, offsetY: 16, blur: 40, spread: 0
  }];
  dlg.resize(520, 340);
  const rootFlex = dlg.addFlexLayout();
  rootFlex.dir = 'column';
  rootFlex.alignItems = 'stretch';
  rootFlex.horizontalSizing = 'fix';
  rootFlex.verticalSizing = 'fix';

  const head = penpot.createBoard();
  head.name = '标题栏';
  head.fills = [];
  const hf = head.addFlexLayout();
  hf.dir = 'row';
  hf.alignItems = 'center';
  hf.justifyContent = 'space-between';
  hf.topPadding = 20;
  hf.leftPadding = 28;
  hf.rightPadding = 16;
  hf.bottomPadding = 8;
  hf.horizontalSizing = 'fill';
  hf.verticalSizing = 'fix';
  const title = storage.mkLabel('关机', 22, { color: '#FFFFFF', bold: true });
  head.appendChild(title);
  if (title.layoutChild) title.layoutChild.horizontalSizing = 'fill';
  const close = penpot.createBoard();
  close.name = '关闭/X';
  close.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.08 }];
  close.borderRadius = 16;
  const cf = close.addFlexLayout();
  cf.dir = 'row'; cf.alignItems = 'center'; cf.justifyContent = 'center';
  close.appendChild(storage.mkLabel('×', 18, { color: '#E8EAED' }));
  close.resize(32, 32);
  head.appendChild(close);
  dlg.appendChild(head);
  if (head.layoutChild) head.layoutChild.horizontalSizing = 'fill';

  const body = penpot.createBoard();
  body.name = '正文';
  body.fills = [];
  const bf = body.addFlexLayout();
  bf.dir = 'column';
  bf.rowGap = 14;
  bf.alignItems = 'stretch';
  bf.topPadding = 8;
  bf.bottomPadding = 24;
  bf.leftPadding = 28;
  bf.rightPadding = 28;
  bf.horizontalSizing = 'fill';
  bf.verticalSizing = 'fill';
  body.appendChild(storage.mkLabel('远程 VDI 主机仍在运行。默认同时关闭远程主机。', 14, { color: '#B0B6C0' }));

  const countdown = penpot.createBoard();
  countdown.name = '倒计时';
  countdown.fills = [{ fillColor: '#FFFFFF', fillOpacity: 0.06 }];
  countdown.borderRadius = 12;
  const cdf = countdown.addFlexLayout();
  cdf.dir = 'column';
  cdf.rowGap = 6;
  cdf.alignItems = 'center';
  cdf.justifyContent = 'center';
  cdf.topPadding = 16;
  cdf.bottomPadding = 16;
  cdf.horizontalSizing = 'fill';
  cdf.verticalSizing = 'fix';
  countdown.appendChild(storage.mkLabel('60', 40, { color: '#FF8A80', bold: true }));
  countdown.appendChild(storage.mkLabel('秒后自动确认关机（含远程主机）', 12, { color: '#9AA0A6' }));
  countdown.resize(460, 96);
  body.appendChild(countdown);
  if (countdown.layoutChild) countdown.layoutChild.horizontalSizing = 'fill';

  const actions = penpot.createBoard();
  actions.name = '操作';
  actions.fills = [];
  const af = actions.addFlexLayout();
  af.dir = 'row';
  af.columnGap = 12;
  af.justifyContent = 'end';
  af.alignItems = 'center';
  af.horizontalSizing = 'fill';
  af.verticalSizing = 'fix';
  const mkBtn = (label, fill, textColor, w) => {
    const b = penpot.createBoard();
    b.name = label;
    b.fills = fill === 'ghost'
      ? [{ fillColor: '#FFFFFF', fillOpacity: 0.08 }]
      : [{ fillColor: fill, fillOpacity: 1 }];
    b.borderRadius = 10;
    const bfx = b.addFlexLayout();
    bfx.dir = 'row'; bfx.alignItems = 'center'; bfx.justifyContent = 'center';
    b.appendChild(storage.mkLabel(label, 14, { color: textColor, bold: fill !== 'ghost' }));
    b.resize(w, 40);
    return b;
  };
  actions.appendChild(mkBtn('仅本机', 'ghost', '#E8EAED', 100));
  actions.appendChild(mkBtn('关机', '#E57373', '#FFFFFF', 100));
  body.appendChild(actions);
  if (actions.layoutChild) actions.layoutChild.horizontalSizing = 'fill';
  dlg.appendChild(body);
  if (body.layoutChild) {
    body.layoutChild.horizontalSizing = 'fill';
    body.layoutChild.verticalSizing = 'fill';
  }
  return dlg;
};

// Single situational status slot on splash (mutually exclusive texts, never listed together).
storage.updateSplashStatus = async function(statusText) {
  await penpot.openPage(penpotUtils.getPageByName('屏 · 启动闪屏'));
  const screen = penpotUtils.findShapeById(storage.screenIds['屏 · 启动闪屏']);
  const center = penpotUtils.findShape(s => s.name === '居中内容', screen);
  if (!center) return { error: 'no center' };

  // drop any old multi-status annotation
  for (const old of penpotUtils.findShapes(s => (s.name || '').includes('轮换') || (s.name || '') === '状态轮换说明', center)) {
    try { old.remove(); } catch (e) {}
  }

  let status = penpotUtils.findShape(s => s.name === '状态位' || s.name === '状态文案', center);
  if (!status) {
    status = penpotUtils.findShapes(s => s.type === 'text', center).find(t =>
      (t.characters || '').includes('…') || (t.characters || '').includes('...') || (t.characters || '').includes('连接')
    );
  }
  if (status && status.type === 'text') {
    status.name = '状态位';
    status.characters = statusText || '正在连接服务器…';
    if (storage.applyNoto) try { storage.applyNoto(status); } catch (e) {}
  }

  if (storage.settleText) await storage.settleText(center, 80);
  return { status: status && status.characters };
};

storage.rebuildPowerMenuPage = async function() {
  await penpot.openPage(penpotUtils.getPageByName('屏 · 电源菜单'));
  await new Promise(r => setTimeout(r, 100));
  const screen = penpotUtils.findShapeById(storage.screenIds['屏 · 电源菜单']);
  if (!screen) return { error: 'no screen' };

  for (const c of [...(screen.children || [])]) {
    try { c.remove(); } catch (e) {}
  }
  for (const child of [...(penpot.root.children || [])]) {
    if (child.id === screen.id) continue;
    try { child.remove(); } catch (e) {}
  }

  const powerBtn = storage.mkPowerButton();
  screen.appendChild(powerBtn);
  penpotUtils.setParentXY(powerBtn, 1920 - 20 - powerBtn.width, 1012);

  const popIn = storage.mkPowerPopover(true);
  screen.appendChild(popIn);
  penpotUtils.setParentXY(popIn, 1920 - 20 - popIn.width, 1012 - 12 - popIn.height);

  try {
    for (const i of [...(powerBtn.interactions || [])]) powerBtn.removeInteraction(i);
    powerBtn.addInteraction('click', {
      type: 'open-overlay',
      destination: popIn,
      relativeTo: powerBtn,
      position: 'top-left',
      closeWhenClickOutside: true,
      addBackgroundOverlay: true,
      animation: { type: 'dissolve', duration: 140, easing: 'ease-out' }
    });
  } catch (e) {}

  const popOut = storage.mkPowerPopover(false);
  penpot.root.appendChild(popOut);
  penpotUtils.setParentXY(popOut, 2000, 80);

  const outLabel = storage.mkLabel('未登录时：仅重启 / 关机', 13, { color: '#6B7280' });
  penpot.root.appendChild(outLabel);
  penpotUtils.setParentXY(outLabel, 2000, 50);

  const dlg = storage.mkShutdownVdiDialog();
  penpot.root.appendChild(dlg);
  penpotUtils.setParentXY(dlg, 2000, 220);

  const note = storage.mkLabel(
    '流程：已登录 → 锁定/注销/重启/关机；关机且 VDI 未关 → 对话框（关机=默认关远程，60s 自动确认 / 仅本机 / 右上×取消）。',
    12,
    { color: '#6B7280' }
  );
  penpot.root.appendChild(note);
  penpotUtils.setParentXY(note, 2000, 590);

  if (storage.settleText) {
    await storage.settleText(powerBtn, 40);
    await storage.settleText(popIn, 60);
    await storage.settleText(popOut, 40);
    await storage.settleText(dlg, 80);
  }

  penpotUtils.setParentXY(powerBtn, 1920 - 20 - powerBtn.width, 1012);
  penpotUtils.setParentXY(popIn, 1920 - 20 - popIn.width, 1012 - 12 - popIn.height);

  return {
    ok: true,
    loggedInItems: (popIn.children || []).map(c => c.name),
    loggedOutItems: (popOut.children || []).map(c => c.name)
  };
};

// —— run fixes ——
const cleaned = [];
for (const name of Object.keys(storage.screenIds || {})) {
  cleaned.push(await storage.cleanPageOrphans(name));
}

const splash = await storage.updateSplashStatus();
const lock = await storage.rebuildLockScreen();
const power = await storage.rebuildPowerMenuPage();

// clean login again after lock chrome (may have left orphans)
cleaned.push(await storage.cleanPageOrphans('屏 · 登录'));
cleaned.push(await storage.cleanPageOrphans('屏 · 登录失败'));

return {
  cleaned,
  splash,
  lock,
  power
};
