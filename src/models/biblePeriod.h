/* biblePeriod.h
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
#ifndef BIBLE_PERIOD_H
#define BIBLE_PERIOD_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_PERIOD (bible_period_get_type ())
G_DECLARE_FINAL_TYPE (Period, bible_period, BIBLE, PERIOD, GOrmModels)

Period      *bible_period_new               (void);

/* Getters */
guint        bible_period_get_id            (Period *self);
const gchar *bible_period_get_name          (Period *self);
const gchar *bible_period_get_description   (Period *self);
gint         bible_period_get_start_year    (Period *self);
gint         bible_period_get_end_year      (Period *self);
const gchar *bible_period_get_date_accuracy (Period *self);
guint        bible_period_get_category_id   (Period *self);
const gchar *bible_period_get_corhex        (Period *self);
guint        bible_period_get_parent_id     (Period *self);
const gchar *bible_period_get_icon          (Period *self);
const gchar *bible_period_get_locale        (Period *self);

/* Setters */
void         bible_period_set_id            (Period      *self, guint        id);
void         bible_period_set_name          (Period      *self, const gchar *name);
void         bible_period_set_description   (Period      *self, const gchar *description);
void         bible_period_set_start_year    (Period      *self, gint         start_year);
void         bible_period_set_end_year      (Period      *self, gint         end_year);
void         bible_period_set_date_accuracy (Period      *self, const gchar *date_accuracy);
void         bible_period_set_category_id   (Period      *self, guint        category_id);
void         bible_period_set_corhex        (Period      *self, const gchar *corhex);
void         bible_period_set_parent_id     (Period      *self, guint        parent_id);
void         bible_period_set_icon          (Period      *self, const gchar *icon);
void         bible_period_set_locale        (Period      *self, const gchar *locale);


GPtrArray*   bible_period_search_by_category_ids (GArray *category_ids, GOrmContext *ctx, GError **error);

G_END_DECLS

#endif /* BIBLE_PERIOD_H */
