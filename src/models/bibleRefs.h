/* bibleRef.h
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

#include <glib-object.h>
#include <gorm/models.h>

#include "bibleBook.h"

G_BEGIN_DECLS

/*
 * Define o tipo BibleRefs e gera as macros padrão:
 * - BIBLE_TYPE_REFS
 * - BIBLE_REFS(obj)
 * - BIBLE_IS_REFS(obj)
 */
#define BIBLE_TYPE_REFS (bible_refs_get_type ())
G_DECLARE_FINAL_TYPE (Refs, bible_refs, BIBLE, REFS, GOrmModels)

Refs *bible_refs_new (void);
Refs *
bible_refs_new_with_data (guint bNumber, guint cNumber,
                          GOrmContext *context, GError **error);

guint bible_refs_get_id       (Refs *self);
void  bible_refs_set_id       (Refs *self, guint id);

guint bible_refs_get_bNumber (Refs *self);
void  bible_refs_set_bNumber (Refs *self, guint b_number);

guint bible_refs_get_cNumber (Refs *self);
void  bible_refs_set_cNumber (Refs *self, guint c_number);

guint bible_refs_get_vCount  (Refs *self);
void  bible_refs_set_vCount  (Refs *self, guint v_count);

Book*
bible_refs_get_book (Refs *refs, gchar *locale,
                     GOrmContext *context, GError **error);

G_END_DECLS
