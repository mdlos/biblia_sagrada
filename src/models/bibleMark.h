/* bibleMark.h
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

#ifndef __BIBLE_MARK_H__
#define __BIBLE_MARK_H__

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_MARK (bible_mark_get_type ())
G_DECLARE_FINAL_TYPE (Mark, bible_mark, BIBLE, MARK, GOrmModels)

/* Construtor */
Mark *bible_mark_new (void);

Mark*
bible_mark_new_with_search (guint bNumber, guint cNumber, guint vNumber,
                            GOrmContext *context, GError **error);

/* Getters e Setters */
guint        bible_mark_get_id         (Mark *self);
void         bible_mark_set_id         (Mark *self, guint id);

guint        bible_mark_get_bNumber   (Mark *self);
void         bible_mark_set_bNumber   (Mark *self, guint bNumber);

guint        bible_mark_get_cNumber   (Mark *self);
void         bible_mark_set_cNumber   (Mark *self, guint cNumber);

guint        bible_mark_get_vNumber   (Mark *self);
void         bible_mark_set_vNumber   (Mark *self, guint vNumber);

const gchar *bible_mark_get_author_uid (Mark *self);
void         bible_mark_set_author_uid (Mark *self, const gchar *author_uid);

const gchar *bible_mark_get_color (Mark *self);
void         bible_mark_set_color (Mark *self, const gchar *color);


GPtrArray *
bible_mark_get_marks (guint bNumber, guint cNumber,
                      GOrmContext *context, GError **error);

G_END_DECLS

#endif /* __BIBLE_MARK_H__ */
