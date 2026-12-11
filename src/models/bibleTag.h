/* bibleTag.h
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
#ifndef BIBLE_TAG_H
#define BIBLE_TAG_H

#include <libgorm.h>

G_BEGIN_DECLS

/*
 * Definição do Tipo e Macros Standard do GObject
 */
#define BIBLE_TYPE_TAG (bible_tag_get_type ())
G_DECLARE_FINAL_TYPE (Tag, bible_tag, BIBLE, TAG, GOrmModels)

/*
 * Função Construtora
 */
Tag *         bible_tag_new           (void);
Tag *         bible_tag_new_with_data (const gchar *text, const gchar *locale);

/*
 * Getters e Setters Públicos
 */
guint         bible_tag_get_id      (Tag *self);
void          bible_tag_set_id      (Tag *self, guint id);

const gchar * bible_tag_get_text    (Tag *self);
void          bible_tag_set_text    (Tag *self, const gchar *text);

const gchar * bible_tag_get_locale  (Tag *self);
void          bible_tag_set_locale  (Tag *self, const gchar *locale);

G_END_DECLS

#endif /* BIBLE_TAG_H */
