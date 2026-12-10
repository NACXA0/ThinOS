await penpot.openPage(penpotUtils.getPageByName('组件 · 状态带'));

const replaceNamed = async (name, maker) => {
  const old = penpotUtils.findShape(s => s.name === name, penpot.root);
  let x = 48, y = 168;
  if (old) { x = Math.round(old.x); y = Math.round(old.y); try { old.remove(); } catch (e) {} }
  const shape = await maker();
  shape.name = name;
  shape.hidden = false;
  penpot.root.appendChild(shape);
  shape.x = x; shape.y = y;
  return { name, w: Math.round(shape.width), h: Math.round(shape.height), x, y };
};

const setTitle = (match, text, name) => {
  const board = penpotUtils.findShape(s => (s.name || '').includes(match), penpot.root);
  if (!board) return null;
  if (name) board.name = name;
  const texts = penpotUtils.findShapes(s => s.type === 'text', board.type === 'text' ? board.parent : board);
  const target = board.type === 'text' ? board : texts[0];
  if (target && target.type === 'text') {
    target.characters = text;
    if (typeof storage.applyNoto === 'function') try { storage.applyNoto(target); } catch (e) {}
  }
  return board && board.name;
};

const results = [];

results.push(await replaceNamed('状态带 / 样例', async () =>
  storage.mkStatusStrip(storage.STRIP_DATA.healthy.compact, { name: '状态带 / 样例', readonly: true })
));

results.push(await replaceNamed('快捷设置 / 开', async () => {
  const p = storage.mkQuickSettings({ name: '快捷设置 / 开', preset: 'healthy' });
  p.hidden = false;
  return p;
}));

results.push(await replaceNamed('快捷设置 / 关', async () => {
  const p = storage.mkQuickSettings({ name: '快捷设置 / 关', preset: 'warnNet' });
  p.hidden = false;
  return p;
}));

results.push(await replaceNamed('样例 / 画面', async () => {
  const p = storage.mkDisplayDetail();
  p.hidden = false;
  return p;
}));

results.push(await replaceNamed('样例 / 音频', async () => {
  const p = storage.mkAudioDetail();
  p.hidden = false;
  return p;
}));

results.push(await replaceNamed('样例 / 负载', async () => {
  const p = storage.mkLoadDetail({ showDisk: true });
  p.hidden = false;
  return p;
}));

// remove obsolete power sample if any
for (const s of [...(penpot.root.children || [])]) {
  const n = (s.name || '').replace(/\s+/g, '');
  if (n === '样例/电源' || n === '设置/power') {
    try { s.remove(); } catch (e) {}
  }
}

setTitle('1. 状态行', '1. 状态行 · 音频/画面/蓝牙/网络/电源/CPU/内存', '标题 / 1. 状态行');
setTitle('2. 快捷设置', '2. 快捷设置 · 四格 + 双宽负载', '标题 / 2. 快捷设置');
setTitle('4. 画面', '4. 画面 · 档位 / 分辨率 / 缩放', '标题 / 4. 画面');
setTitle('8. 负载', '8. 负载 · CPU / 内存 / 电源 / 可选磁盘', '标题 / 8. 负载');

// bump preview底 if exists
const preview = penpotUtils.findShape(s => (s.name || '').includes('预览底'), penpot.root);
if (preview) {
  // leave as-is
}

return { results, titles: ['1','2','4','8'] };
