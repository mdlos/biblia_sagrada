/* biblePersonFunction.h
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

#ifndef BIBLE_PERSON_FUNCTION_H
#define BIBLE_PERSON_FUNCTION_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_PERSON_FUNCTION (bible_person_function_get_type ())
G_DECLARE_FINAL_TYPE (PersonFunction, bible_person_function, BIBLE, PERSON_FUNCTION, GOrmModels)

PersonFunction *bible_person_function_new               (void);

/* Getters */
guint           bible_person_function_get_id            (PersonFunction *self);
guint           bible_person_function_get_person_id     (PersonFunction *self);
const gchar    *bible_person_function_get_name          (PersonFunction *self);
const gchar    *bible_person_function_get_title         (PersonFunction *self);
const gchar    *bible_person_function_get_icon          (PersonFunction *self);
const gchar    *bible_person_function_get_place         (PersonFunction *self);
gint            bible_person_function_get_start_year    (PersonFunction *self);
gint            bible_person_function_get_end_year      (PersonFunction *self);
const gchar    *bible_person_function_get_date_accuracy (PersonFunction *self);
const gchar    *bible_person_function_get_corhex        (PersonFunction *self);
const gchar    *bible_person_function_get_locale        (PersonFunction *self);

/* Setters */
void            bible_person_function_set_id            (PersonFunction *self, guint        id);
void            bible_person_function_set_person_id     (PersonFunction *self, guint        person_id);
void            bible_person_function_set_name          (PersonFunction *self, const gchar *name);
void            bible_person_function_set_title         (PersonFunction *self, const gchar *title);
void            bible_person_function_set_icon          (PersonFunction *self, const gchar *icon);
void            bible_person_function_set_place         (PersonFunction *self, const gchar *place);
void            bible_person_function_set_start_year    (PersonFunction *self, gint         start_year);
void            bible_person_function_set_end_year      (PersonFunction *self, gint         end_year);
void            bible_person_function_set_date_accuracy (PersonFunction *self, const gchar *date_accuracy);
void            bible_person_function_set_corhex        (PersonFunction *self, const gchar *corhex);
void            bible_person_function_set_locale        (PersonFunction *self, const gchar *locale);

G_END_DECLS

#endif /* BIBLE_PERSON_FUNCTION_H */
