/* biblePerson.h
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

#ifndef BIBLE_PERSON_H
#define BIBLE_PERSON_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_PERSON (bible_person_get_type ())
G_DECLARE_FINAL_TYPE (Person, bible_person, BIBLE, PERSON, GOrmModels)

Person      *bible_person_new               (void);

/* Getters */
guint        bible_person_get_id            (Person *self);
const gchar *bible_person_get_name          (Person *self);
const gchar *bible_person_get_title         (Person *self);
const gchar *bible_person_get_icon          (Person *self);
gint         bible_person_get_year_birth    (Person *self);
gint         bible_person_get_year_death    (Person *self);
const gchar *bible_person_get_date_accuracy (Person *self);
const gchar *bible_person_get_group_title   (Person *self);
const gchar *bible_person_get_biography     (Person *self);
const gchar *bible_person_get_corhex        (Person *self);
const gchar *bible_person_get_reference     (Person *self);
const gchar *bible_person_get_locale        (Person *self);

/* Setters */
void         bible_person_set_id            (Person      *self, guint        id);
void         bible_person_set_name          (Person      *self, const gchar *name);
void         bible_person_set_title         (Person      *self, const gchar *title);
void         bible_person_set_icon          (Person      *self, const gchar *icon);
void         bible_person_set_year_birth    (Person      *self, gint         year_birth);
void         bible_person_set_year_death    (Person      *self, gint         year_death);
void         bible_person_set_date_accuracy (Person      *self, const gchar *date_accuracy);
void         bible_person_set_group_title   (Person      *self, const gchar *group_title);
void         bible_person_set_biography     (Person      *self, const gchar *biography);
void         bible_person_set_corhex        (Person      *self, const gchar *corhex);
void         bible_person_set_reference     (Person      *self, const gchar *reference);
void         bible_person_set_locale        (Person      *self, const gchar *locale);

G_END_DECLS

#endif /* BIBLE_PERSON_H */
