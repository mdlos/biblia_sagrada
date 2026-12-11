/* bibleNote.h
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
#ifndef BIBLE_NOTE_H
#define BIBLE_NOTE_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_NOTE (bible_note_get_type())
G_DECLARE_FINAL_TYPE (Note, bible_note, BIBLE, NOTE, GOrmModels)

/* Construtor */
Note *bible_note_new (void);
Note *bible_note_new_with_data (guint bNumber, guint cNumber, guint vNumber);

/* Getters e Setters */
guint        bible_note_get_id         (Note *self);
void         bible_note_set_id         (Note *self, guint id);

guint        bible_note_get_bNumber    (Note *self);
void         bible_note_set_bNumber    (Note *self, guint bNumber);

guint        bible_note_get_cNumber    (Note *self);
void         bible_note_set_cNumber    (Note *self, guint cNumber);

guint        bible_note_get_vNumber    (Note *self);
void         bible_note_set_vNumber    (Note *self, guint vNumber);

const gchar *bible_note_get_changeDt   (Note *self);
void         bible_note_set_changeDt   (Note *self, const gchar *changeDt);

guint        bible_note_get_mark       (Note *self);
void         bible_note_set_mark       (Note *self, guint mark);

const gchar *bible_note_get_note       (Note *self);
void         bible_note_set_note       (Note *self, const gchar *note);

const gchar *bible_note_get_locale     (Note *self);
void         bible_note_set_locale     (Note *self, const gchar *locale);

const gchar *bible_note_get_author_uid (Note *self);
void         bible_note_set_author_uid (Note *self, const gchar *author_uid);


GPtrArray*
bible_note_search__in (gchar *locale, guint bNumber, guint cNumber, guint vNumber, GOrmContext *ctx);

G_END_DECLS

#endif /* BIBLE_NOTE_H */
