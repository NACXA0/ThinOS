# ThinOS GUI design tokens

Source of truth for visuals: `assets/design-baseline/` (Penpot export).
Implementation: GTK3 + [`ui/gui/data/gtk.css`](../ui/gui/data/gtk.css).
Reference canvas: **1920×1080**. Layouts are responsive; sizes below are prefer/max at 1080p.

See also [`gtk3-metrics.md`](gtk3-metrics.md) (touch targets + Adwaita base).

## Colors — session (dark chrome)

| Token | Value | Use |
|-------|-------|-----|
| `session.bg.tl` | `#1B2233` | Wallpaper gradient top-left |
| `session.bg.tr` | `#293047` | Wallpaper gradient top-right |
| `session.bg.br` | `#282F45` | Wallpaper gradient bottom |
| `session.card` | `#FFFFFF` | Login / error / select-vm window |
| `session.entry.on-card` | `#EBEBEB` | Login fields |
| `session.entry.on-lock` | `#464C60` | Lock password row |
| `session.text` | `#FFFFFF` | Logo, clock, status glyphs |
| `session.text.muted` | `#E9EAEC` | Date, secondary |
| `accent.primary` | `#3584E4` | Login button, admin selection |
| `accent.qs-on` | `#4F5DC8` | QS on tiles |
| `accent.power` | `#E53935` | Session power pill (login + lock) |
| `accent.error` | `#E53935` | Destructive (aligned to power) |
| `splash.orb` | `#7C5DCB` | Splash TO circle |
| `qs.panel` | `#141820` | QS / power menu surface |
| `qs.tile-off` | `#2A313E` | QS off tiles / load well |
| `power.menu` | `#29303D` | Power popover |
| `ring.cpu` | `#2EC27E` | Processor ring |
| `ring.mem` | `#F5C211` | Memory ring |
| `ring.pwr` | `#62A0EA` | Power ring |
| `bt.connected` | `#26A269` | Bluetooth connected |

## Colors — admin (light floating window)

| Token | Value | Use |
|-------|-------|-----|
| `admin.window` | `#F6F5F4` | Window chrome |
| `admin.content` | `#FFFFFF` | Content pane |
| `admin.sidebar` | `#EBEBEB` | Sidebar |
| `admin.text` | `#2E3436` | Body |
| `admin.border` | `#CDC7C2` | Dividers |
| `admin.success.bg` | `#D6F5E3` | Connect success strip |
| `admin.success.fg` | `#1B7A3A` | Success text |

## Typography

Font: Cantarell / 文泉驿微米黑.

| Role | Size | Weight |
|------|------|--------|
| Splash / login wordmark | 28–32pt | bold |
| Splash TO monogram | ~28pt in ~94px circle | bold |
| Login card title | 18pt | bold |
| Lock clock | 64pt | regular |
| Lock date | 16pt | regular |
| Body / form labels | 12pt | bold (labels) / regular (hints 13pt) |
| Status band caption | 11pt | regular |
| Power pill label | 13pt | bold |
| Select-vm back | 13pt | bold (+ icon) |
| VM card title | 14pt | bold |
| VM card meta / metric | 11–12pt | regular |
| QS header | 17pt | bold |
| QS tile label | 12pt | regular |
| Sidebar item | 11–12pt | regular |

Element meaning (fixed chrome vs live data): [`docs/design/ui-semantics.md`](../docs/design/ui-semantics.md).

## Radii

| Element | px |
|---------|-----|
| QS panel | 18 |
| Login / error card | 14 |
| Admin / select-vm window | 12 |
| Buttons / entries / QS tiles | 10 |
| Power pill | 12 |
| Lock arrow button | full circle |

## Shadows

| Surface | Spec |
|---------|------|
| QS panel | `0 18px 42px rgba(0,0,0,0.55)` |
| Power menu | `0 12px 32px rgba(0,0,0,0.45)` |
| Shutdown dialog | `0 16px 40px rgba(0,0,0,0.40)` |
| Error / login card | soft `0 8px 24px rgba(0,0,0,0.35)` |
| Admin window | `0 16px 40px rgba(0,0,0,0.45)` |

## Spacing

- Control min height: **44px**
- Status band inset: top/end **32–40px**
- Power pill inset: end/bottom **20–24px**
- Login card side pad: **~28px**
- QS pad / row gap: **12px**; tile gap **10–12px**
- Admin sidebar prefer width: **210px** (~20% of window)
- Form rhythm: 8 / 12 / 16px vertical

## 1080p reference geometry (prefer sizes)

| Surface | Prefer |
|---------|--------|
| Login card | 400×480, centered, slightly below mid |
| Error card (collapsed) | ~480×200 |
| Select-vm window | ~980×478 |
| Admin window | ~1080×700 (cap width on ultrawide) |
| QS panel | ~378×526 |
| Power menu | ~360×306 |
| Splash orb | ~94px diameter |

## Responsive rules

1. Session chrome always fills the display; gradient stretches.
2. Floating surfaces use center alignment + `width-request` prefer with min/max; scale down on narrow screens.
3. Ultrawide: cap admin/select-vm width (~1080–1200); keep centered margins.
4. Narrow (≤1366): shrink floats; select-vm cards may scroll horizontally; never clip primary actions or status band.
5. Margins are relative to edges — never hard-code absolute X for 1920-only.
6. Acceptance overlay at **1920×1080** (±4px boxes). Spot-check 1280×800 and 1366×768 for clip/overlap only.

## Motion

- Dissolve / crossfade: **140–180ms**, ease-out
- Splash progress: visible pulse or determinate short fill
- Power countdown: label `关机(Ns)` each second
