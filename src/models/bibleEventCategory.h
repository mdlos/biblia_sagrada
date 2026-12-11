/* bibleEventCategory.h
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

#ifndef BIBLE_EVENT_CATEGORY_H
#define BIBLE_EVENT_CATEGORY_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_EVENT_CATEGORY (bible_event_category_get_type ())
G_DECLARE_FINAL_TYPE (EventCategory, bible_event_category, BIBLE, EVENT_CATEGORY, GOrmModels)

EventCategory *bible_event_category_new      (void);

/* Getters */
guint          bible_event_category_get_id     (EventCategory *self);
const gchar   *bible_event_category_get_name   (EventCategory *self);
const gchar   *bible_event_category_get_locale (EventCategory *self);

/* Setters */
void           bible_event_category_set_id     (EventCategory *self, guint        id);
void           bible_event_category_set_name   (EventCategory *self, const gchar *name);
void           bible_event_category_set_locale (EventCategory *self, const gchar *locale);


GPtrArray     *bible_event_category_search_locale (gchar *locale, GOrmContext *ctx, GError **error);

G_END_DECLS

#endif /* BIBLE_EVENT_CATEGORY_H */
