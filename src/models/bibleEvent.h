/* bibleEvent.h
 *
 * Copyright 2026 Teofanes Paz
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#pragma once

#ifndef BIBLE_EVENT_H
#define BIBLE_EVENT_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_EVENT (bible_event_get_type ())
G_DECLARE_FINAL_TYPE (Event, bible_event, BIBLE, EVENT, GOrmModels)

Event       *bible_event_new               (void);

/* Getters */
guint        bible_event_get_id            (Event *self);
const gchar *bible_event_get_title         (Event *self);
const gchar *bible_event_get_description   (Event *self);
gint         bible_event_get_start_year    (Event *self);
guint        bible_event_get_start_month   (Event *self);
guint        bible_event_get_start_day     (Event *self);
gint         bible_event_get_end_year      (Event *self);
const gchar *bible_event_get_date_accuracy (Event *self);
guint        bible_event_get_category_id   (Event *self);
const gchar *bible_event_get_corhex        (Event *self);
guint        bible_event_get_period_id     (Event *self);
const gchar *bible_event_get_icon          (Event *self);
guint        bible_event_get_priority      (Event *self);
const gchar *bible_event_get_locale        (Event *self);

/* Setters */
void         bible_event_set_id            (Event       *self, guint        id);
void         bible_event_set_title         (Event       *self, const gchar *title);
void         bible_event_set_description   (Event       *self, const gchar *description);
void         bible_event_set_start_year    (Event       *self, gint         start_year);
void         bible_event_set_start_month   (Event       *self, guint        start_month);
void         bible_event_set_start_day     (Event       *self, guint        start_day);
void         bible_event_set_end_year      (Event       *self, gint         end_year);
void         bible_event_set_date_accuracy (Event       *self, const gchar *date_accuracy);
void         bible_event_set_category_id   (Event       *self, guint        category_id);
void         bible_event_set_corhex        (Event       *self, const gchar *corhex);
void         bible_event_set_period_id     (Event       *self, guint        period_id);
void         bible_event_set_icon          (Event       *self, const gchar *icon);
void         bible_event_set_priority      (Event       *self, guint        priority);
void         bible_event_set_locale        (Event       *self, const gchar *locale);


GPtrArray*   bible_event_search_by_category_ids (GArray *category_ids, GOrmContext *ctx, GError **error);

G_END_DECLS

#endif /* BIBLE_EVENT_H */
