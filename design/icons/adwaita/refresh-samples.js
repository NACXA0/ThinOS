await penpot.openPage(penpotUtils.getPageByName('组件 · 状态带'));

// cleanup stray test icons
for (const s of [...(penpot.root.children || [])]) {
  if (/^icon\s*\//.test(s.name || '')) {
    try { s.remove(); } catch (e) {}
  }
}

const replaceNamed = (name, maker, x, y) => {
  const old = penpotUtils.findShape(s => s.name === name, penpot.root);
  if (old) {
    x = Math.round(old.x); y = Math.round(old.y);
    try { old.remove(); } catch (e) {}
  }
  const shape = maker();
  shape.name = name;
  shape.hidden = false;
  penpot.root.appendChild(shape);
  shape.x = x; shape.y = y;
  return { name, w: Math.round(shape.width), h: Math.round(shape.height), x, y };
};

const results = [];

// strip sample
{
  const data = storage.STRIP_DATA.healthy;
  const strip = await storage.mkStatusStrip(data.compact, { name: '状态带 / 样例', readonly: true });
  const old = penpotUtils.findShape(s => s.name === '状态带 / 样例', penpot.root);
  let x = 72, y = 168;
  if (old) { x = Math.round(old.x); y = Math.round(old.y); try { old.remove(); } catch(e){} }
  penpot.root.appendChild(strip);
  strip.x = x; strip.y = y;
  results.push({ name: strip.name, w: Math.round(strip.width), h: Math.round(strip.height) });
}

// QS on/off
{
  const qsOn = storage.mkQuickSettings({ name: '快捷设置 / 开', preset: 'healthy' });
  qsOn.hidden = false;
  const oldOn = penpotUtils.findShape(s => s.name === '快捷设置 / 开', penpot.root);
  let x = 48, y = 296;
  if (oldOn) { x = Math.round(oldOn.x); y = Math.round(oldOn.y); try { oldOn.remove(); } catch(e){} }
  penpot.root.appendChild(qsOn);
  qsOn.x = x; qsOn.y = y;
  results.push({ name: qsOn.name, w: Math.round(qsOn.width), h: Math.round(qsOn.height) });

  const qsOff = storage.mkQuickSettings({ name: '快捷设置 / 关', preset: 'warnNet' });
  qsOff.hidden = false;
  const oldOff = penpotUtils.findShape(s => s.name === '快捷设置 / 关', penpot.root);
  x = 48; y = 800;
  if (oldOff) { x = Math.round(oldOff.x); y = Math.round(oldOff.y); try { oldOff.remove(); } catch(e){} }
  penpot.root.appendChild(qsOff);
  qsOff.x = x; qsOff.y = y;
  results.push({ name: qsOff.name, w: Math.round(qsOff.width), h: Math.round(qsOff.height) });
}

results.push(replaceNamed('样例 / 音频', () => {
  const p = storage.mkAudioDetail();
  p.hidden = false;
  return p;
}, 48, 1616));

results.push(replaceNamed('样例 / 网络', () => {
  const p = storage.mkNetDetail({ preset: 'healthy' });
  p.hidden = false;
  return p;
}, 48, 2616));

results.push(replaceNamed('样例 / 蓝牙', () => {
  const p = storage.mkBtDetail();
  p.hidden = false;
  return p;
}, 48, 2116));

results.push(replaceNamed('样例 / 画面', () => {
  const p = storage.mkDisplayDetail();
  p.hidden = false;
  return p;
}, 48, 1336));

// Load sample + title
{
  let title = penpotUtils.findShape(s => (s.name || '').includes('8. 负载') || (s.name || '') === '标题 / 8. 负载', penpot.root);
  if (!title) {
    title = storage.mkLabel('8. 负载 · CPU / 内存 / 磁盘', 16, { color: '#E8EAED', bold: true });
    title.name = '标题 / 8. 负载';
    penpot.root.appendChild(title);
    title.x = 48; title.y = 3160;
  }
  const load = storage.mkLoadDetail();
  load.name = '样例 / 负载';
  load.hidden = false;
  const old = penpotUtils.findShape(s => s.name === '样例 / 负载', penpot.root);
  if (old) try { old.remove(); } catch(e){}
  penpot.root.appendChild(load);
  load.x = 48; load.y = 3200;
  results.push({ name: load.name, w: Math.round(load.width), h: Math.round(load.height) });
}

// Update audio section title
{
  const t = penpotUtils.findShape(s => (s.name || '').includes('5. 音频'), penpot.root);
  if (t && t.type === 'text') {
    t.characters = '5. 音频 · 仅显示设备名';
  } else if (t) {
    // may be a board with label inside — leave
  }
}

return { refreshed: results };
