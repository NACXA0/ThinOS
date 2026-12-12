/* Circular progress ring for QS load row (Penpot qs rings). */
#ifndef THINOS_GUI_RING_H
#define THINOS_GUI_RING_H

#include <gtk/gtk.h>

GtkWidget *thin_ring_new(double fraction, const char *percent_label,
                         const char *caption, double r, double g, double b);

#endif
