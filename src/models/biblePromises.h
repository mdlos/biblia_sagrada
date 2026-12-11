/* biblePromises.h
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

#ifndef BIBLE_PROMISES_H
#define BIBLE_PROMISES_H

#include <glib-object.h>
#include <gorm/models.h>

#include "bibleBook.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_PROMISES (bible_promises_get_type())

G_DECLARE_FINAL_TYPE (Promises, bible_promises, BIBLE, PROMISES, GOrmModels)

/* Construtor */
Promises *bible_promises_new (void);
Promises*
bible_promises_new_ramdom (GOrmContext *context, GError **error);

/* Getters */
guint bible_promises_get_id           (Promises *self);
guint bible_promises_get_bNumber      (Promises *self);
guint bible_promises_get_cNumber      (Promises *self);
guint bible_promises_get_tovNumber    (Promises *self);
guint bible_promises_get_fromvNumber  (Promises *self);
Book*
bible_promises_get_book (Promises *promises,
                         const gchar *locale,
                         GOrmContext *context, GError **error);

/* Setters */
void  bible_promises_set_id            (Promises *self, guint id);
void  bible_promises_set_bNumber       (Promises *self, guint bNumber);
void  bible_promises_set_cNumber       (Promises *self, guint cNumber);
void  bible_promises_set_tovNumber     (Promises *self, guint tovNumber);
void  bible_promises_set_fromvNumber   (Promises *self, guint fromvNumber);

gchar*
bible_promises_get_vText (Promises *self, GOrmContext *context, GError **error);

GPtrArray*
bible_promises_get_tags  (Promises *self, const gchar *locale, GOrmContext *context, GError **error);

G_END_DECLS

#endif /* BIBLE_PROMISES_H */
