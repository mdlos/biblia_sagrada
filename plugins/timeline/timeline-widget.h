/* timeline-widget.h
 *
 * Copyright 2026 Teofanes Paz
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 */

#pragma once
#ifndef BIBLE_TIMELINE_WIDGET_H
#define BIBLE_TIMELINE_WIDGET_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_TIMELINE_WIDGET (bible_timeline_widget_get_type ())
G_DECLARE_FINAL_TYPE (BibleTimelineWidget, bible_timeline_widget, BIBLE, TIMELINE_WIDGET, GtkWidget)

GtkWidget *bible_timeline_widget_new          (void);

/* Controles de Zoom e Navegação */
void       bible_timeline_widget_zoom_in      (BibleTimelineWidget *self);
void       bible_timeline_widget_zoom_out     (BibleTimelineWidget *self);
void       bible_timeline_widget_reset_zoom   (BibleTimelineWidget *self);
void       bible_timeline_widget_jump_to_year (BibleTimelineWidget *self,
                                               gint                 year);

/* Configuração de Dados e Filtros (conectados aos modelos libgorm) */
void       bible_timeline_widget_set_periods  (BibleTimelineWidget *self,
                                               GPtrArray           *periods);
void       bible_timeline_widget_set_events   (BibleTimelineWidget *self,
                                               GPtrArray           *events);
void       bible_timeline_widget_set_functions(BibleTimelineWidget *self,
                                               GPtrArray           *functions);

G_END_DECLS

#endif /* BIBLE_TIMELINE_WIDGET_H */
