import gi
gi.require_version("Gtk", "3.0")
from gi.repository import Gtk, GLib
Gtk.init([])
prov = Gtk.CssProvider()
try:
    prov.load_from_path("/tmp/gtk.css")
    print("CSS load OK")
except GLib.Error as e:
    print("CSS load FAIL:", e)