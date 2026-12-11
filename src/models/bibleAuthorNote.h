/* bibleAuthorNote.h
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
#ifndef __BIBLE_AUTHOR_NOTE_H__
#define __BIBLE_AUTHOR_NOTE_H__

#include <glib-object.h>
#include <gorm/models.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_AUTHOR_NOTE (bible_author_note_get_type ())
G_DECLARE_FINAL_TYPE (AuthorNote, bible_author_note, BIBLE, AUTHOR_NOTE, GOrmModels)

/* Construtor */
AuthorNote  *bible_author_note_new           (void);
AuthorNote  *bible_author_note_new_by_uid    (const gchar *v_code, GOrmContext *context, GError **error);

/* Getters */
const gchar *bible_author_note_get_uid        (AuthorNote *self);
const gchar *bible_author_note_get_full_name  (AuthorNote *self);
const gchar *bible_author_note_get_public_name(AuthorNote *self);
const gchar *bible_author_note_get_date_birth (AuthorNote *self);
const gchar *bible_author_note_get_email      (AuthorNote *self);

/* Setters */
void         bible_author_note_set_uid        (AuthorNote *self, const gchar *uid);
void         bible_author_note_set_full_name  (AuthorNote *self, const gchar *full_name);
void         bible_author_note_set_public_name(AuthorNote *self, const gchar *public_name);
void         bible_author_note_set_date_birth (AuthorNote *self, const gchar *date_birth);
void         bible_author_note_set_email      (AuthorNote *self, const gchar *email);
G_END_DECLS

#endif /* __BIBLE_AUTHOR_NOTE_H__ */
