#include "ring.h"

#include <math.h>
#include <string.h>

typedef struct {
  double fraction;
  char percent[16];
  char caption[32];
  double r, g, b;
} ThinRing;

static void draw_centered_text(cairo_t *cr, const char *text, double cx,
                               double cy, const char *font_desc,
                               double r, double g, double b, double a) {
  PangoLayout *layout = pango_cairo_create_layout(cr);
  PangoFontDescription *desc = pango_font_description_from_string(font_desc);
  pango_layout_set_font_description(layout, desc);
  pango_font_description_free(desc);
  pango_layout_set_text(layout, text ? text : "", -1);
  int tw = 0, th = 0;
  pango_layout_get_pixel_size(layout, &tw, &th);
  cairo_set_source_rgba(cr, r, g, b, a);
  cairo_move_to(cr, cx - tw / 2.0, cy - th / 2.0);
  pango_cairo_show_layout(cr, layout);
  g_object_unref(layout);
}

static gboolean ring_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
  ThinRing *ring = data;
  GtkAllocation alloc;
  gtk_widget_get_allocation(widget, &alloc);
  double size = MIN(alloc.width, alloc.height);
  double cx = alloc.width / 2.0;
  double cy = alloc.height / 2.0 - 8;
  double radius = size * 0.30;
  double lw = MAX(4.0, size * 0.07);

  cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
  cairo_set_line_width(cr, lw);
  cairo_set_source_rgba(cr, 1, 1, 1, 0.14);
  cairo_arc(cr, cx, cy, radius, 0, 2 * G_PI);
  cairo_stroke(cr);

  double frac = CLAMP(ring->fraction, 0.0, 1.0);
  if (frac > 0.001) {
    cairo_set_source_rgb(cr, ring->r, ring->g, ring->b);
    cairo_arc(cr, cx, cy, radius, -G_PI / 2.0,
              -G_PI / 2.0 + 2 * G_PI * frac);
    cairo_stroke(cr);
  }

  /* Percent in ring — Pango so glyphs stay readable at QS tile sizes */
  draw_centered_text(cr, ring->percent, cx, cy, "Cantarell Bold 15", 1, 1, 1,
                     1.0);
  draw_centered_text(cr, ring->caption, cx, cy + radius + lw + 10,
                     "Cantarell 11", 1, 1, 1, 0.72);
  return FALSE;
}

static void ring_destroy(gpointer data, GClosure *closure) {
  (void)closure;
  g_free(data);
}

GtkWidget *thin_ring_new(double fraction, const char *percent_label,
                         const char *caption, double r, double g, double b) {
  ThinRing *ring = g_new0(ThinRing, 1);
  ring->fraction = fraction;
  g_strlcpy(ring->percent, percent_label ? percent_label : "",
            sizeof(ring->percent));
  g_strlcpy(ring->caption, caption ? caption : "", sizeof(ring->caption));
  ring->r = r;
  ring->g = g;
  ring->b = b;

  GtkWidget *da = gtk_drawing_area_new();
  gtk_widget_set_size_request(da, 108, 112);
  gtk_widget_set_hexpand(da, TRUE);
  g_signal_connect_data(da, "draw", G_CALLBACK(ring_draw), ring, ring_destroy,
                        0);
  return da;
}
