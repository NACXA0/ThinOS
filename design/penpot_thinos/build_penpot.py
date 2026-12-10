#!/usr/bin/env python3
"""Generate design/penpot_thinos/thinos-gui.penpot (Penpot v3 ZIP)."""
from __future__ import annotations

import json
import uuid
import zipfile
from pathlib import Path

OUT = Path(__file__).resolve().parent / "thinos-gui.penpot"
FILE_ID = str(uuid.uuid5(uuid.NAMESPACE_URL, "thinos-gui-file"))
ROOT = "00000000-0000-0000-0000-000000000000"

BG = "#f6f5f4"
FG = "#2e3436"
ACCENT = "#3584e4"
ERR = "#c01c28"
BORDER = "#cdc7c2"


def uid(name: str) -> str:
    return str(uuid.uuid5(uuid.NAMESPACE_URL, f"thinos:{name}"))


def selrect(x, y, w, h):
    return {"x": x, "y": y, "width": w, "height": h}


def points(x, y, w, h):
    return [
        {"x": x, "y": y},
        {"x": x + w, "y": y},
        {"x": x + w, "y": y + h},
        {"x": x, "y": y + h},
    ]


def base(shape_id, name, typ, x, y, w, h, parent, frame):
    return {
        "id": shape_id,
        "name": name,
        "type": typ,
        "x": x,
        "y": y,
        "width": w,
        "height": h,
        "selrect": selrect(x, y, w, h),
        "points": points(x, y, w, h),
        "transform": [1, 0, 0, 1, 0, 0],
        "transformInverse": [1, 0, 0, 1, 0, 0],
        "parentId": parent,
        "frameId": frame,
    }


def frame(name, x, y, w, h, page_id, children_ids):
    fid = uid(f"frame:{name}")
    s = base(fid, name, "frame", x, y, w, h, ROOT, fid)
    s["shapes"] = children_ids
    s["fills"] = [{"fillColor": BG, "fillOpacity": 1}]
    s["hideInViewer"] = False
    s["showContent"] = True
    return fid, s


def rect(name, x, y, w, h, parent, frame_id, color=BG, radius=5):
    rid = uid(f"rect:{name}:{x}:{y}")
    s = base(rid, name, "rect", x, y, w, h, parent, frame_id)
    s["fills"] = [{"fillColor": color, "fillOpacity": 1}]
    s["strokes"] = [{"strokeColor": BORDER, "strokeOpacity": 1, "strokeWidth": 1}]
    s["r1"] = s["r2"] = s["r3"] = s["r4"] = radius
    return rid, s


def text(name, x, y, w, h, parent, frame_id, content, size=14, color=FG):
    tid = uid(f"text:{name}:{content[:20]}:{x}:{y}")
    s = base(tid, name, "text", x, y, w, h, parent, frame_id)
    s["content"] = {
        "type": "root",
        "children": [
            {
                "type": "paragraph-set",
                "children": [
                    {
                        "type": "paragraph",
                        "children": [
                            {
                                "text": content,
                                "font-size": str(size),
                                "font-family": "sourcesanspro",
                                "font-weight": "400",
                                "fill-color": color,
                                "fill-opacity": 1,
                            }
                        ],
                    }
                ],
            }
        ],
    }
    return tid, s


def button(name, x, y, w, h, parent, frame_id, label, suggested=False):
    shapes = {}
    cid = []
    bg = ACCENT if suggested else "#e0e0e0"
    fg = "#ffffff" if suggested else FG
    rid, rs = rect(f"{name}-bg", x, y, max(w, 88), max(h, 44), parent, frame_id, bg)
    shapes[rid] = rs
    cid.append(rid)
    tid, ts = text(f"{name}-lbl", x + 12, y + 12, w - 24, 24, parent, frame_id, label, 14, fg)
    shapes[tid] = ts
    cid.append(tid)
    return cid, shapes


def entry(name, x, y, w, h, parent, frame_id, placeholder=""):
    shapes = {}
    cid = []
    rid, rs = rect(f"{name}-bg", x, y, w, max(h, 44), parent, frame_id, "#ffffff")
    shapes[rid] = rs
    cid.append(rid)
    if placeholder:
        tid, ts = text(
            f"{name}-ph", x + 8, y + 12, w - 16, 20, parent, frame_id, placeholder, 13, "#888888"
        )
        shapes[tid] = ts
        cid.append(tid)
    return cid, shapes


def add_screen(pages, page_name, frame_name, w, h, builder):
    page_id = uid(f"page:{page_name}")
    shapes = {}
    child_ids = []
    fid, fs = frame(frame_name, 0, 0, w, h, page_id, [])
    shapes[fid] = fs
    # root page frame list
    extra = builder(fid, shapes)
    child_ids.extend(extra)
    shapes[fid]["shapes"] = child_ids
    # page root shape container
    root_shape = base(ROOT, "Root Frame", "frame", 0, 0, w, h, ROOT, ROOT)
    root_shape["shapes"] = [fid]
    shapes[ROOT] = root_shape
    pages.append(
        {
            "id": page_id,
            "name": page_name,
            "shapes": shapes,
        }
    )


def build_login(fid, shapes, subtitle="", hint=""):
    ids = []
    tid, ts = text("logo", 860, 200, 200, 40, fid, fid, "ThinOS", 28)
    shapes[tid] = ts
    ids.append(tid)
    tid, ts = text("title", 900, 260, 120, 30, fid, fid, "登录", 18)
    shapes[tid] = ts
    ids.append(tid)
    c, s = entry("user", 800, 320, 320, 44, fid, fid, "用户名")
    shapes.update(s)
    ids.extend(c)
    c, s = entry("pass", 800, 380, 320, 44, fid, fid, "密码")
    shapes.update(s)
    ids.extend(c)
    if hint:
        tid, ts = text("hint", 800, 440, 320, 40, fid, fid, hint, 13, ERR)
        shapes[tid] = ts
        ids.append(tid)
    c, s = button("login", 800, 500, 320, 44, fid, fid, "登录", True)
    shapes.update(s)
    ids.extend(c)
    c, s = button("power", 1800, 1000, 88, 44, fid, fid, "电源")
    shapes.update(s)
    ids.extend(c)
    if subtitle:
        tid, ts = text("sub", 800, 560, 400, 24, fid, fid, subtitle, 12)
        shapes[tid] = ts
        ids.append(tid)
    return ids


def main():
    pages_meta = []
    all_pages = []

    # Components page
    def components(fid, shapes):
        ids = []
        y = 40
        for label, fn in [
            ("Label", lambda: text("c-label", 40, y, 200, 24, fid, fid, "标签 Label", 14)[0:2]),
        ]:
            pass
        items = [
            ("组件：按钮默认 34→热区 44",),
        ]
        tid, ts = text("h", 40, 20, 600, 30, fid, fid, "GTK3 组件（非 libadwaita）", 20)
        shapes[tid] = ts
        ids.append(tid)
        c, s = button("c-btn", 40, 80, 120, 44, fid, fid, "普通按钮")
        shapes.update(s)
        ids.extend(c)
        c, s = button("c-btn2", 180, 80, 120, 44, fid, fid, "建议按钮", True)
        shapes.update(s)
        ids.extend(c)
        c, s = entry("c-entry", 40, 150, 280, 44, fid, fid, "输入框 Entry")
        shapes.update(s)
        ids.extend(c)
        tid, ts = text("note", 40, 220, 700, 60, fid, fid,
                       "GNOME Components / Adwaita Design Kit = GTK4 风格，仅作布局参考。", 12)
        shapes[tid] = ts
        ids.append(tid)
        # VM tile
        rid, rs = rect("tile", 40, 300, 180, 100, fid, fid, "#ffffff")
        shapes[rid] = rs
        ids.append(rid)
        tid, ts = text("tn", 50, 320, 160, 24, fid, fid, "桌面A", 14)
        shapes[tid] = ts
        ids.append(tid)
        tid, ts = text("tb", 50, 360, 160, 20, fid, fid, "运行中", 12, ACCENT)
        shapes[tid] = ts
        ids.append(tid)
        return ids

    add_screen(all_pages, "00-components", "Components", 1200, 800, components)

    # 1080 screens
    screens = [
        ("01-splash", "Splash", lambda fid, sh: (
            sh.update({}),
            (lambda ids=[]: (
                ids.append(text("l", 860, 400, 200, 40, fid, fid, "ThinOS", 28)[0]) or
                sh.update({text("l", 860, 400, 200, 40, fid, fid, "ThinOS", 28)[0]: text("l", 860, 400, 200, 40, fid, fid, "ThinOS", 28)[1]}) or
                ids
            ))()
        )),
    ]

    def splash(fid, shapes):
        ids = []
        tid, ts = text("logo", 860, 420, 200, 40, fid, fid, "ThinOS", 28)
        shapes[tid] = ts
        ids.append(tid)
        tid, ts = text("msg", 800, 480, 320, 30, fid, fid, "正在连接服务器…", 16)
        shapes[tid] = ts
        ids.append(tid)
        return ids

    def connecting(fid, shapes):
        ids = []
        tid, ts = text("p", 800, 400, 400, 30, fid, fid, "启动虚拟机…", 18)
        shapes[tid] = ts
        ids.append(tid)
        tid, ts = text("h", 700, 450, 520, 40, fid, fid, "首次启动可能需要几分钟，请勿关机", 14)
        shapes[tid] = ts
        ids.append(tid)
        c, s = button("cancel", 880, 520, 160, 44, fid, fid, "取消")
        shapes.update(s)
        ids.extend(c)
        return ids

    def vm_select(fid, shapes):
        ids = []
        tid, ts = text("t", 800, 80, 300, 30, fid, fid, "选择虚拟机", 18)
        shapes[tid] = ts
        ids.append(tid)
        for i, (n, st, col) in enumerate(
            [("桌面A", "运行中", ACCENT), ("桌面B", "已关机", "#888")]
        ):
            x = 600 + i * 220
            rid, rs = rect(f"t{i}", x, 200, 180, 100, fid, fid, "#fff")
            shapes[rid] = rs
            ids.append(rid)
            tid, ts = text(f"n{i}", x + 10, 220, 160, 24, fid, fid, n, 14)
            shapes[tid] = ts
            ids.append(tid)
            tid, ts = text(f"s{i}", x + 10, 260, 160, 20, fid, fid, st, 12, col)
            shapes[tid] = ts
            ids.append(tid)
        return ids

    def error(fid, shapes):
        ids = []
        tid, ts = text("t", 800, 360, 300, 40, fid, fid, "网络错误", 22, ERR)
        shapes[tid] = ts
        ids.append(tid)
        tid, ts = text("b", 700, 420, 500, 40, fid, fid, "无法连接 Ravada。请检查网络与时钟。", 14)
        shapes[tid] = ts
        ids.append(tid)
        tid, ts = text("c", 700, 480, 500, 30, fid, fid, "请联系管理员 / helpdesk@example.com", 12)
        shapes[tid] = ts
        ids.append(tid)
        c, s = button("r", 880, 540, 160, 44, fid, fid, "重试", True)
        shapes.update(s)
        ids.extend(c)
        return ids

    def lock(fid, shapes):
        ids = []
        tid, ts = text("clk", 860, 300, 200, 80, fid, fid, "14:35", 48)
        shapes[tid] = ts
        ids.append(tid)
        tid, ts = text("h", 900, 400, 120, 30, fid, fid, "解锁", 16)
        shapes[tid] = ts
        ids.append(tid)
        c, s = entry("p", 800, 450, 320, 44, fid, fid, "密码")
        shapes.update(s)
        ids.extend(c)
        c, s = button("u", 860, 520, 200, 44, fid, fid, "解锁", True)
        shapes.update(s)
        ids.extend(c)
        c, s = button("pw", 1800, 1000, 88, 44, fid, fid, "电源")
        shapes.update(s)
        ids.extend(c)
        return ids

    def session_bar(hidden, fid, shapes):
        ids = []
        rid, rs = rect("desk", 0, 0, 1920, 1080, fid, fid, "#1a1a1a")
        shapes[rid] = rs
        ids.append(rid)
        tid, ts = text("d", 800, 500, 300, 30, fid, fid, "（示意 SPICE 桌面）", 14, "#aaa")
        shapes[tid] = ts
        ids.append(tid)
        if not hidden:
            rid, rs = rect("bar", 0, 1032, 1920, 48, fid, fid, "#e8e8e8")
            shapes[rid] = rs
            ids.append(rid)
            c, s = button("vol", 12, 1034, 88, 44, fid, fid, "音量")
            shapes.update(s)
            ids.extend(c)
            tid, ts = text("net", 120, 1044, 100, 24, fid, fid, "网络:通", 13)
            shapes[tid] = ts
            ids.append(tid)
            tid, ts = text("clk", 1800, 1044, 80, 24, fid, fid, "14:35", 13)
            shapes[tid] = ts
            ids.append(tid)
        else:
            tid, ts = text("hint", 800, 1040, 300, 24, fid, fid, "底栏隐藏 · 移到底边滑出", 12, "#666")
            shapes[tid] = ts
            ids.append(tid)
        return ids

    def admin_tab(fid, shapes):
        ids = []
        tid, ts = text("t", 40, 20, 300, 30, fid, fid, "管理面板", 18)
        shapes[tid] = ts
        ids.append(tid)
        for i, name in enumerate(["连接", "网络诊断", "档位", "USB 名单", "电源策略", "关于"]):
            c, s = button(f"tab{i}", 40 + i * 140, 70, 120, 44, fid, fid, name, i == 0)
            shapes.update(s)
            ids.extend(c)
        tid, ts = text(
            "banner",
            40,
            140,
            900,
            40,
            fid,
            fid,
            "已写入本机覆盖。无盘终端重启后恢复服务器配置。下次会话生效。",
            13,
        )
        shapes[tid] = ts
        ids.append(tid)
        return ids

    def flow(fid, shapes):
        ids = []
        tid, ts = text(
            "f",
            40,
            40,
            1000,
            200,
            fid,
            fid,
            "SPLASH→LOGIN→CONNECTING→VM_SELECT→SESSION\n"
            "AUTH→LOGIN · 网络/无VM→ERROR · 空闲→LOCK · 重连AUTH→LOGIN\n"
            "详见 docs/gui-protocol.md 与状态机",
            14,
        )
        shapes[tid] = ts
        ids.append(tid)
        return ids

    def note(fid, shapes):
        ids = []
        tid, ts = text(
            "n",
            40,
            40,
            1000,
            300,
            fid,
            fid,
            "说明：Penpot Hub「GNOME Components」为 GTK4/libadwaita。\n"
            "本文件按 Debian 13 GTK3 Adwaita 度量 + 44px 热区绘制。\n"
            "功能 GUI 本轮不追求像素还原本原型。",
            14,
        )
        shapes[tid] = ts
        ids.append(tid)
        return ids

    specs = [
        ("00-components", "Components", 1200, 800, components),
        ("01-splash", "Splash 1080", 1920, 1080, splash),
        ("02-login", "Login 1080", 1920, 1080, lambda f, s: build_login(f, s)),
        ("02b-login-auth", "Login auth fail", 1920, 1080, lambda f, s: build_login(f, s, hint="用户名或密码错误")),
        ("02c-login-expired", "Login cred expired", 1920, 1080, lambda f, s: build_login(f, s, hint="登录凭据已失效，请重新登录")),
        ("03-connecting", "Connecting", 1920, 1080, connecting),
        ("04-vm-select", "VM Select", 1920, 1080, vm_select),
        ("05-error", "Error", 1920, 1080, error),
        ("06-lock", "Lock", 1920, 1080, lock),
        ("07-admin", "Admin", 1920, 1080, admin_tab),
        ("08-session-hidden", "Session bar hidden", 1920, 1080, lambda f, s: session_bar(True, f, s)),
        ("09-session-shown", "Session bar shown", 1920, 1080, lambda f, s: session_bar(False, f, s)),
        ("10-login-1280x1024", "Login 1280x1024", 1280, 1024, lambda f, s: build_login(f, s, subtitle="5:4 密度核对")),
        ("11-flow", "Flow", 1400, 600, flow),
        ("12-note", "Note GTK4≠target", 1200, 600, note),
    ]

    # rebuild all_pages cleanly
    all_pages = []
    for pname, fname, w, h, builder in specs:
        page_id = uid(f"page:{pname}")
        shapes = {}
        fid, fs = frame(fname, 100, 100, w, h, page_id, [])
        shapes[fid] = fs
        child_ids = builder(fid, shapes)
        shapes[fid]["shapes"] = child_ids
        root = base(ROOT, "Root Frame", "frame", 0, 0, w + 200, h + 200, ROOT, ROOT)
        root["shapes"] = [fid]
        root["fills"] = [{"fillColor": "#e5e5e5", "fillOpacity": 1}]
        shapes[ROOT] = root
        all_pages.append({"id": page_id, "name": pname, "shapes": shapes})

    features = [
        "fdata/path-data",
        "fdata/shape-data-type",
        "components/v2",
        "layout/grid",
    ]

    manifest = {
        "version": 1,
        "type": "penpot/export-files",
        "generatedBy": "thinos/build_penpot.py",
        "refer": "penpot",
        "files": [{"id": FILE_ID, "name": "ThinOS GUI", "features": features}],
        "relations": [],
    }

    file_meta = {
        "id": FILE_ID,
        "name": "ThinOS GUI",
        "revn": 1,
        "vern": 0,
        "createdAt": "2026-12-10T00:00:00.000Z",
        "modifiedAt": "2026-12-10T00:00:00.000Z",
        "isShared": False,
        "features": features,
        "migrations": [],
        "options": {"componentsV2": True},
    }

    OUT.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(OUT, "w", compression=zipfile.ZIP_DEFLATED) as z:
        z.writestr("manifest.json", json.dumps(manifest, indent=2))
        z.writestr(f"files/{FILE_ID}.json", json.dumps(file_meta, indent=2))
        for i, page in enumerate(all_pages):
            pid = page["id"]
            page_meta = {
                "id": pid,
                "name": page["name"],
                "index": i,
                "background": "#FFFFFF",
            }
            z.writestr(
                f"files/{FILE_ID}/pages/{pid}.json",
                json.dumps(page_meta, indent=2),
            )
            for sid, shape in page["shapes"].items():
                z.writestr(
                    f"files/{FILE_ID}/pages/{pid}/{sid}.json",
                    json.dumps(shape, indent=2),
                )

    print(f"Wrote {OUT} ({OUT.stat().st_size} bytes, {len(all_pages)} pages)")


if __name__ == "__main__":
    main()
