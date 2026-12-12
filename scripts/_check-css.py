#!/usr/bin/env python3
from pathlib import Path
import gi

gi.require_version("Gtk", "3.0")
from gi.repository import Gtk, GLib

p = Path("/home/vdi-lab/thinos-git/ui/gui/data/gtk.css")
b = p.read_bytes()
print("size", len(b), "cr", b.count(b"\r"))
for cand in (
    "/usr/local/thinos/share/gui/gtk.css",
    "/usr/local/thinos/gui/gtk.css",
    str(p),
):
    print("exists", cand, Path(cand).is_file())

Gtk.init([])
prov = Gtk.CssProvider()
try:
    prov.load_from_path(str(p))
    print("CSS load OK")
except GLib.Error as e:
    print("CSS load FAIL:", e)
