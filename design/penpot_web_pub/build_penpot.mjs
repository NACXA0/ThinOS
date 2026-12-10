#!/usr/bin/env node
/** Generate design/penpot_web_pub/thinos-web-pub.penpot (Penpot v3 ZIP). */
import fs from "fs";
import path from "path";
import crypto from "crypto";
import { fileURLToPath } from "url";
import { createWriteStream } from "fs";
import { pipeline } from "stream/promises";
import { Readable } from "stream";
import zlib from "zlib";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const OUT = path.join(__dirname, "thinos-web-pub.penpot");
const ROOT = "00000000-0000-0000-0000-000000000000";

const PAPER = "#f4f8fa";
const SURFACE = "#ffffff";
const INK = "#0c1a22";
const INK_SOFT = "#2a3f4d";
const MUTED = "#5a7383";
const LINE = "#d5e2ea";
const TEAL = "#0f766e";
const TEAL_BRIGHT = "#14b8a6";
const HERO = "#073b42";
const MIST = "#e6f4f2";
const WHITE = "#ffffff";

function uid(name) {
  return crypto.createHash("sha1").update(`thinos-web:${name}`).digest("hex").replace(
    /(.{8})(.{4})(.{4})(.{4})(.{12}).*/,
    "$1-$2-$3-$4-$5"
  );
}

const FILE_ID = uid("file");

function selrect(x, y, w, h) {
  return { x, y, width: w, height: h };
}
function points(x, y, w, h) {
  return [
    { x, y },
    { x: x + w, y },
    { x: x + w, y: y + h },
    { x, y: y + h },
  ];
}
function base(shape_id, name, typ, x, y, w, h, parent, frame) {
  return {
    id: shape_id,
    name,
    type: typ,
    x,
    y,
    width: w,
    height: h,
    selrect: selrect(x, y, w, h),
    points: points(x, y, w, h),
    transform: [1, 0, 0, 1, 0, 0],
    transformInverse: [1, 0, 0, 1, 0, 0],
    parentId: parent,
    frameId: frame,
  };
}
function frame(name, x, y, w, h, fill = PAPER) {
  const fid = uid(`frame:${name}`);
  const s = base(fid, name, "frame", x, y, w, h, ROOT, fid);
  s.shapes = [];
  s.fills = [{ fillColor: fill, fillOpacity: 1 }];
  s.hideInViewer = false;
  s.showContent = true;
  return [fid, s];
}
function rect(name, x, y, w, h, parent, frame_id, color = SURFACE, radius = 12, stroke = null) {
  const rid = uid(`rect:${name}:${x}:${y}:${w}`);
  const s = base(rid, name, "rect", x, y, w, h, parent, frame_id);
  s.fills = [{ fillColor: color, fillOpacity: 1 }];
  if (stroke) s.strokes = [{ strokeColor: stroke, strokeOpacity: 1, strokeWidth: 1 }];
  s.r1 = s.r2 = s.r3 = s.r4 = radius;
  return [rid, s];
}
function text(name, x, y, w, h, parent, frame_id, content, size = 14, color = INK, weight = "400") {
  const tid = uid(`text:${name}:${content.slice(0, 24)}:${x}:${y}`);
  const s = base(tid, name, "text", x, y, w, h, parent, frame_id);
  s.content = {
    type: "root",
    children: [
      {
        type: "paragraph-set",
        children: [
          {
            type: "paragraph",
            children: [
              {
                text: content,
                "font-size": String(size),
                "font-family": "sourcesanspro",
                "font-weight": weight,
                "fill-color": color,
                "fill-opacity": 1,
              },
            ],
          },
        ],
      },
    ],
  };
  return [tid, s];
}
function add(ids, shapes, pair) {
  const [sid, shape] = pair;
  shapes[sid] = shape;
  ids.push(sid);
}

function navBar(fid, shapes, ids, active = "首页") {
  add(ids, shapes, rect("nav", 0, 0, 1440, 68, fid, fid, SURFACE, 0, LINE));
  add(ids, shapes, text("brand", 48, 22, 120, 28, fid, fid, "ThinOS", 20, INK, "700"));
  const links = ["首页", "产品", "解决方案", "使用教程", "下载", "定价", "关于"];
  let x = 200;
  for (const link of links) {
    const color = link === active ? TEAL : INK_SOFT;
    const weight = link === active ? "700" : "600";
    add(ids, shapes, text(`nav-${link}`, x, 24, 80, 24, fid, fid, link, 13, color, weight));
    x += 88;
  }
  add(ids, shapes, rect("cta-biz", 1120, 16, 100, 36, fid, fid, SURFACE, 18, LINE));
  add(ids, shapes, text("cta-biz-l", 1134, 24, 80, 22, fid, fid, "商务合作", 12, INK_SOFT, "600"));
  add(ids, shapes, rect("cta-dl", 1232, 16, 100, 36, fid, fid, TEAL_BRIGHT, 18));
  add(ids, shapes, text("cta-dl-l", 1250, 24, 80, 22, fid, fid, "免费下载", 12, WHITE, "700"));
}

function footerBar(fid, shapes, ids, y = 820) {
  add(ids, shapes, rect("footer", 0, y, 1440, 80, fid, fid, SURFACE, 0, LINE));
  add(ids, shapes, text("f-brand", 48, y + 28, 100, 24, fid, fid, "ThinOS", 16, INK, "700"));
  add(
    ids,
    shapes,
    text("f-copy", 200, y + 30, 900, 24, fid, fid, "本体开源免费，技术支持按需付费。", 13, MUTED)
  );
}

function pageHome(fid, shapes) {
  const ids = [];
  navBar(fid, shapes, ids, "首页");
  add(ids, shapes, rect("hero", 0, 68, 1440, 420, fid, fid, HERO, 0));
  add(ids, shapes, text("h-brand", 80, 160, 400, 64, fid, fid, "ThinOS", 56, WHITE, "700"));
  add(ids, shapes, text("h-title", 80, 240, 480, 40, fid, fid, "开机即连桌面", 28, WHITE, "600"));
  add(
    ids,
    shapes,
    text("h-lead", 80, 300, 520, 48, fid, fid, "开源瘦客户端，让桌面云触手可及。插上网线就能上班。", 16, "#b6e4df")
  );
  add(ids, shapes, rect("btn-dl", 80, 380, 120, 44, fid, fid, TEAL_BRIGHT, 22));
  add(ids, shapes, text("btn-dl-l", 104, 392, 90, 24, fid, fid, "免费下载", 14, WHITE, "700"));
  add(ids, shapes, rect("btn-g", 220, 380, 140, 44, fid, fid, "#0a5c57", 22, "#5eead4"));
  add(ids, shapes, text("btn-g-l", 240, 392, 110, 24, fid, fid, "使用教程", 14, WHITE, "600"));
  add(ids, shapes, text("sec1", 80, 520, 300, 32, fid, fid, "产品简介", 22, INK, "700"));
  add(ids, shapes, rect("intro", 80, 565, 1280, 100, fid, fid, SURFACE, 16, LINE));
  add(
    ids,
    shapes,
    text(
      "intro-t",
      104,
      590,
      1200,
      50,
      fid,
      fid,
      "软件本体开源免费；需要部署协助或生产保障时，再选择付费技术支持。",
      15,
      INK_SOFT
    )
  );
  add(ids, shapes, text("sec2", 80, 700, 300, 28, fid, fid, "核心能力", 20, INK, "700"));
  ["即开即连", "终端更干净", "流畅体验", "三种交付"].forEach((title, i) => {
    const x = 80 + i * 330;
    add(ids, shapes, rect(`tile${i}`, x, 740, 300, 90, fid, fid, SURFACE, 14, LINE));
    add(ids, shapes, text(`tile${i}-t`, x + 20, 770, 260, 28, fid, fid, title, 16, INK, "700"));
  });
  return ids;
}

function pageInner(fid, shapes, active, title, subtitle, blocks) {
  const ids = [];
  navBar(fid, shapes, ids, active);
  add(ids, shapes, text("ph", 80, 110, 900, 48, fid, fid, title, 36, INK, "700"));
  add(ids, shapes, text("ps", 80, 170, 900, 40, fid, fid, subtitle, 16, MUTED));
  let y = 240;
  blocks.forEach(([h, body], i) => {
    add(ids, shapes, rect(`b${i}`, 80, y, 1280, 110, fid, fid, SURFACE, 14, LINE));
    add(ids, shapes, text(`b${i}-h`, 104, y + 22, 600, 28, fid, fid, h, 18, INK, "700"));
    add(ids, shapes, text(`b${i}-p`, 104, y + 58, 1200, 36, fid, fid, body, 14, INK_SOFT));
    y += 130;
  });
  footerBar(fid, shapes, ids, 820);
  return ids;
}

function pagePricing(fid, shapes) {
  const ids = [];
  navBar(fid, shapes, ids, "定价");
  add(ids, shapes, text("ph", 80, 110, 900, 48, fid, fid, "订阅与支持", 36, INK, "700"));
  add(
    ids,
    shapes,
    text("ps", 80, 170, 1000, 36, fid, fid, "软件始终可用；收费只针对技术支持与服务能力。", 16, MUTED)
  );
  const plans = [
    ["社区版", "免费", "学习 / 试点", false],
    ["基础支持版", "¥1,299 / 次", "小团队", false],
    ["专业支持版", "¥5,999 / 年", "生产推荐", true],
  ];
  plans.forEach(([name, price, tag, featured], i) => {
    const x = 80 + i * 430;
    const stroke = featured ? TEAL_BRIGHT : LINE;
    add(ids, shapes, rect(`p${i}`, x, 240, 400, 420, fid, fid, SURFACE, 16, stroke));
    add(ids, shapes, rect(`p${i}-tag`, x + 24, 264, 120, 28, fid, fid, MIST, 14));
    add(ids, shapes, text(`p${i}-tag-l`, x + 36, 268, 100, 22, fid, fid, tag, 12, TEAL, "700"));
    add(ids, shapes, text(`p${i}-n`, x + 24, 310, 300, 32, fid, fid, name, 22, INK, "700"));
    add(ids, shapes, text(`p${i}-pr`, x + 24, 360, 300, 40, fid, fid, price, 28, INK, "700"));
    ["软件本体完整", "文档与教程", "支持按计划提供"].forEach((line, j) => {
      add(ids, shapes, text(`p${i}-l${j}`, x + 24, 430 + j * 36, 340, 28, fid, fid, "· " + line, 14, INK_SOFT));
    });
    const btnC = featured ? TEAL_BRIGHT : SURFACE;
    const btnStroke = featured ? null : LINE;
    add(ids, shapes, rect(`p${i}-btn`, x + 24, 580, 160, 44, fid, fid, btnC, 22, btnStroke));
    add(
      ids,
      shapes,
      text(
        `p${i}-btn-l`,
        x + 48,
        592,
        120,
        24,
        fid,
        fid,
        featured ? "商务沟通" : "了解更多",
        14,
        featured ? WHITE : INK_SOFT,
        "700"
      )
    );
  });
  add(ids, shapes, rect("biz", 80, 700, 1280, 90, fid, fid, MIST, 14));
  add(ids, shapes, text("biz-h", 104, 720, 400, 28, fid, fid, "商务合作", 18, INK, "700"));
  add(
    ids,
    shapes,
    text(
      "biz-p",
      104,
      752,
      1100,
      28,
      fid,
      fid,
      "采购支持、渠道合作、定制交付与试点评估 — biz@thinos.example",
      14,
      INK_SOFT
    )
  );
  return ids;
}

function pageTokens(fid, shapes) {
  const ids = [];
  add(ids, shapes, text("h", 40, 30, 600, 36, fid, fid, "品牌色板 · web-pub", 24, INK, "700"));
  const swatches = [
    ["Hero", HERO],
    ["Teal", TEAL],
    ["Teal Bright", TEAL_BRIGHT],
    ["Mist", MIST],
    ["Paper", PAPER],
    ["Ink", INK],
  ];
  swatches.forEach(([name, color], i) => {
    const x = 40 + (i % 3) * 280;
    const y = 100 + Math.floor(i / 3) * 160;
    add(ids, shapes, rect(`sw${i}`, x, y, 240, 100, fid, fid, color, 12, LINE));
    add(ids, shapes, text(`sw${i}-n`, x, y + 110, 240, 24, fid, fid, `${name}  ${color}`, 13, MUTED));
  });
  add(
    ids,
    shapes,
    text(
      "note",
      40,
      460,
      900,
      80,
      fid,
      fid,
      "对应实现：web-pub/css/site.css\n页面：首页 / 产品 / 解决方案 / 使用教程 / 下载 / 定价 / 关于",
      14,
      INK_SOFT
    )
  );
  return ids;
}

function crc32(buf) {
  let c = ~0;
  for (let i = 0; i < buf.length; i++) {
    c ^= buf[i];
    for (let k = 0; k < 8; k++) c = c & 1 ? (c >>> 1) ^ 0xedb88320 : c >>> 1;
  }
  return ~c >>> 0;
}

/** Minimal ZIP writer (store or deflate). */
function writeZip(filePath, entries) {
  const chunks = [];
  const central = [];
  let offset = 0;

  for (const [name, data] of entries) {
    const raw = Buffer.isBuffer(data) ? data : Buffer.from(data, "utf8");
    const compressed = zlib.deflateRawSync(raw);
    const nameBuf = Buffer.from(name, "utf8");
    const crc = crc32(raw);
    const local = Buffer.alloc(30 + nameBuf.length);
    local.writeUInt32LE(0x04034b50, 0);
    local.writeUInt16LE(20, 4);
    local.writeUInt16LE(0, 6);
    local.writeUInt16LE(8, 8); // deflate
    local.writeUInt16LE(0, 10);
    local.writeUInt16LE(0, 12);
    local.writeUInt32LE(crc, 14);
    local.writeUInt32LE(compressed.length, 18);
    local.writeUInt32LE(raw.length, 22);
    local.writeUInt16LE(nameBuf.length, 26);
    local.writeUInt16LE(0, 28);
    nameBuf.copy(local, 30);
    chunks.push(local, compressed);

    const cen = Buffer.alloc(46 + nameBuf.length);
    cen.writeUInt32LE(0x02014b50, 0);
    cen.writeUInt16LE(20, 4);
    cen.writeUInt16LE(20, 6);
    cen.writeUInt16LE(0, 8);
    cen.writeUInt16LE(8, 10);
    cen.writeUInt16LE(0, 12);
    cen.writeUInt16LE(0, 14);
    cen.writeUInt32LE(crc, 16);
    cen.writeUInt32LE(compressed.length, 20);
    cen.writeUInt32LE(raw.length, 24);
    cen.writeUInt16LE(nameBuf.length, 28);
    cen.writeUInt16LE(0, 30);
    cen.writeUInt16LE(0, 32);
    cen.writeUInt16LE(0, 34);
    cen.writeUInt16LE(0, 36);
    cen.writeUInt32LE(0, 38);
    cen.writeUInt32LE(offset, 42);
    nameBuf.copy(cen, 46);
    central.push(cen);
    offset += local.length + compressed.length;
  }

  const centralStart = offset;
  const centralBuf = Buffer.concat(central);
  const end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0);
  end.writeUInt16LE(0, 4);
  end.writeUInt16LE(0, 6);
  end.writeUInt16LE(entries.length, 8);
  end.writeUInt16LE(entries.length, 10);
  end.writeUInt32LE(centralBuf.length, 12);
  end.writeUInt32LE(centralStart, 16);
  end.writeUInt16LE(0, 20);

  fs.writeFileSync(filePath, Buffer.concat([...chunks, centralBuf, end]));
}

const specs = [
  ["00-tokens", "Tokens", 1000, 600, PAPER, pageTokens],
  ["01-home", "Home 1440", 1440, 900, PAPER, pageHome],
  [
    "02-product",
    "Product",
    1440,
    900,
    PAPER,
    (f, s) =>
      pageInner(f, s, "产品", "产品介绍", "开源瘦客户端，让企业与学校轻松使用云桌面。", [
        ["我们解决什么问题", "终端专用云桌面入口：开机即登录，本地尽量不留业务数据。"],
        ["交付方式", "网络启动 · 安装到电脑 · 安装到 U 盘，按现场灵活选择。"],
        ["安全与体验", "业务桌面在服务器侧；共享工位换人登录即可。"],
      ]),
  ],
  [
    "03-solution",
    "Solution",
    1440,
    900,
    PAPER,
    (f, s) =>
      pageInner(f, s, "解决方案", "云桌面终端解决方案", "教室机房、办公大厅、呼叫中心与分支机构。", [
        ["方案概述", "云桌面跑在服务器，ThinOS 只做开机—登录—进桌面。"],
        ["数据更安心", "数据集中 + 终端轻量，降低散落与乱拷风险。"],
        ["成本优势", "本体开源免费；环境统一，扩容更快。"],
      ]),
  ],
  [
    "04-guide",
    "Guide",
    1440,
    900,
    PAPER,
    (f, s) =>
      pageInner(f, s, "使用教程", "使用教程", "面向员工与现场管理员，不堆开发细节。", [
        ["员工三步", "启动终端 → 输入账号 → 进入办公桌面。"],
        ["管理员上手", "下载成品 → 选交付方式 → 配置试登录 → 批量推广。"],
        ["遇到问题", "先查网络与账号；生产环境可购买技术支持。"],
      ]),
  ],
  [
    "05-download",
    "Download",
    1440,
    900,
    PAPER,
    (f, s) =>
      pageInner(f, s, "下载", "下载 ThinOS", "软件本体开源免费。需要协助时再购买技术支持。", [
        ["官方发布包", "系统镜像、界面包与网启文件。"],
        ["内网分发", "由 IT 放到内网仓库，统一提供给机房与分支。"],
        ["代部署", "选择基础或专业支持，协助落地。"],
      ]),
  ],
  ["06-pricing", "Pricing", 1440, 900, PAPER, pagePricing],
  [
    "07-about",
    "About",
    1440,
    900,
    PAPER,
    (f, s) =>
      pageInner(f, s, "关于", "关于 ThinOS", "本体开源、支持付费——让云桌面更好连、更好管。", [
        ["我们在做什么", "降低云桌面终端门槛，学校与企业用得起、用得稳。"],
        ["商务与合作", "技术支持、试点评估、渠道分销与联合方案。"],
        ["联系我们", "biz@thinos.example（上线前替换）"],
      ]),
  ],
];

const allPages = [];
for (const [pname, fname, w, h, fill, builder] of specs) {
  const page_id = uid(`page:${pname}`);
  const shapes = {};
  const [fid, fs] = frame(fname, 80, 80, w, h, fill);
  shapes[fid] = fs;
  const child_ids = builder(fid, shapes);
  shapes[fid].shapes = child_ids;
  const root = base(ROOT, "Root Frame", "frame", 0, 0, w + 160, h + 160, ROOT, ROOT);
  root.shapes = [fid];
  root.fills = [{ fillColor: "#e8eef2", fillOpacity: 1 }];
  shapes[ROOT] = root;
  allPages.push({ id: page_id, name: pname, shapes });
}

const features = ["fdata/path-data", "fdata/shape-data-type", "components/v2", "layout/grid"];
const manifest = {
  version: 1,
  type: "penpot/export-files",
  generatedBy: "thinos/design/penpot_web_pub/build_penpot.mjs",
  refer: "penpot",
  files: [{ id: FILE_ID, name: "ThinOS Web Pub", features }],
  relations: [],
};
const fileMeta = {
  id: FILE_ID,
  name: "ThinOS Web Pub",
  revn: 1,
  vern: 0,
  createdAt: "2026-12-10T00:00:00.000Z",
  modifiedAt: "2026-12-10T00:00:00.000Z",
  isShared: false,
  features,
  migrations: [],
  options: { componentsV2: true },
};

const entries = [
  ["manifest.json", JSON.stringify(manifest, null, 2)],
  [`files/${FILE_ID}.json`, JSON.stringify(fileMeta, null, 2)],
];

allPages.forEach((page, i) => {
  const pid = page.id;
  entries.push([
    `files/${FILE_ID}/pages/${pid}.json`,
    JSON.stringify({ id: pid, name: page.name, index: i, background: "#FFFFFF" }, null, 2),
  ]);
  for (const [sid, shape] of Object.entries(page.shapes)) {
    entries.push([`files/${FILE_ID}/pages/${pid}/${sid}.json`, JSON.stringify(shape, null, 2)]);
  }
});

writeZip(OUT, entries);
console.log(`Wrote ${OUT} (${fs.statSync(OUT).size} bytes, ${allPages.length} pages)`);
