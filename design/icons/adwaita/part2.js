function recolorSvgGroup(root, color) {
  const stack = [root];
  while (stack.length) {
    const s = stack.pop();
    if (s.fills && s.fills.length) {
      const next = s.fills.map(f => {
        const o = { ...f };
        if (o.fillColor) o.fillColor = color;
        return o;
      });
      s.fills = next;
    }
    if (s.strokes && s.strokes.length) {
      s.strokes = s.strokes.map(st => {
        const o = { ...st };
        if (o.strokeColor) o.strokeColor = color;
        return o;
      });
    }
    for (const c of (s.children || [])) stack.push(c);
  }
}

storage.ensureAdwaitaIcons = async function() {
  if (storage.ADWAITA_COMPS && Object.keys(storage.ADWAITA_COMPS).length > 10) return storage.ADWAITA_COMPS;
  storage.ADWAITA_COMPS = storage.ADWAITA_COMPS || {};
  const page = penpotUtils.getPageByName('组件 · 状态带') || penpot.currentPage;
  await penpot.openPage(page);
  // staging board off-canvas
  let stage = penpotUtils.findShape(s => s.name === '_AdwaitaIconStage', penpot.root);
  if (!stage) {
    stage = penpot.createBoard();
    stage.name = '_AdwaitaIconStage';
    stage.fills = [];
    penpot.root.appendChild(stage);
    stage.x = -4000; stage.y = 0;
    stage.resize(400, 800);
  }
  for (const [kind, svg] of Object.entries(storage.ADWAITA_SVG || {})) {
    if (storage.ADWAITA_COMPS[kind]) continue;
    const g = penpot.createShapeFromSvg(svg);
    if (!g) continue;
    g.name = 'adwaita/' + kind;
    stage.appendChild(g);
    penpotUtils.setParentXY(g, 8, 8 + Object.keys(storage.ADWAITA_COMPS).length * 24);
    recolorSvgGroup(g, '#F1F3F4');
    g.resize(16, 16);
    const comp = penpot.library.local.createComponent([g]);
    comp.name = 'adwaita/' + kind;
    storage.ADWAITA_COMPS[kind] = comp.name;
  }
  return storage.ADWAITA_COMPS;
};

storage.mkIcon = function(kind, color = '#F1F3F4', size = 18) {
  const box = penpot.createBoard();
  box.name = 'icon/' + kind;
  box.fills = [];
  box.resize(size, size);
  const mapKind = kind === 'wifi' ? 'wifi3' : kind;
  const compName = (storage.ADWAITA_COMPS && storage.ADWAITA_COMPS[mapKind]) || ('adwaita/' + mapKind);
  try {
    let inst;
    try { inst = storage.inst(compName, { detach: true, w: size, h: size }); }
    catch (e) {
      // try find by name in local
      const comp = (penpot.library.local.components || []).find(c => c.name === compName || c.name.endsWith('/' + mapKind));
      if (!comp) throw e;
      inst = comp.instance();
      inst.detach();
      inst.resize(size, size);
    }
    inst.name = 'svg/' + mapKind;
    box.appendChild(inst);
    penpotUtils.setParentXY(inst, 0, 0);
    recolorSvgGroup(inst, color);
    return box;
  } catch (e) {
    // last resort: library audio-volume already in GNOME
    if (mapKind === 'audio') {
      try {
        const inst = storage.inst('audio-volume-medium-symbolic', { detach: true, w: size, h: size });
        box.appendChild(inst);
        penpotUtils.setParentXY(inst, 0, 0);
        return box;
      } catch (e2) {}
    }
    box.name = 'icon/' + kind + '/missing';
    return box;
  }
};