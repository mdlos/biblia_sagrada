/* bibleVerse.h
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
#ifndef BIBLE_VERSE_H
#define BIBLE_VERSE_H

#include <glib-object.h>
#include <gorm/models.h>

#include "bibleBook.h"
#include "bibleRefs.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_VERSE (bible_verse_get_type ())

G_DECLARE_FINAL_TYPE (Verse, bible_verse, BIBLE, VERSE, GOrmModels)

Verse *bible_verse_new (void);

Verse *
bible_verse_new_with_data (gchar* locale, guint bNumber, guint cNumber, guint vNumber, GOrmContext *context, GError **error);

Verse* bible_verse_new_with_data_version (guint version_id, guint bNumber, guint cNumber, guint vNumber, GOrmContext *context, GError **error);

/* Getters e Setters Públicos */
guint        bible_verse_get_id       (Verse       *self);
void         bible_verse_set_id       (Verse       *self,
                                       guint        id);

const gchar *bible_verse_get_locale   (Verse       *self);
void         bible_verse_set_locale   (Verse       *self,
                                       const gchar *locale);

void         bible_verse_set_book    (Verse       *verse, Book *book);
Book*        bible_verse_get_book    (Verse       *verse, GOrmContext *context, GError **error);
guint        bible_verse_get_bNumber (Verse       *self);
void         bible_verse_set_bNumber (Verse       *self,
                                      guint        b_number);

guint        bible_verse_get_cNumber (Verse       *self);
void         bible_verse_set_cNumber (Verse       *self,
                                      guint        c_number);

guint        bible_verse_get_vNumber (Verse       *self);
void         bible_verse_set_vNumber (Verse       *self,
                                      guint        v_number);

const gchar *bible_verse_get_vText   (Verse       *self);
void         bible_verse_set_vText   (Verse       *self,
                                      const gchar *v_text);


guint        bible_verse_get_version_id (Verse *self);
void         bible_verse_set_version_id (Verse *self,
                                         guint version_id);

GPtrArray* bible_verse_search__in     (guint version, guint bNumber, guint cNumber,
                                       GOrmContext *ctx);
GPtrArray* bible_verse_search_by_refs (Refs *refs, guint version,
                                       GOrmContext *ctx);

G_END_DECLS

#endif /* BIBLE_VERSE_H */
