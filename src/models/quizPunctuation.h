/* quizPunctuation.h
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
#ifndef QUIZ_PUNCTUATION_H
#define QUIZ_PUNCTUATION_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define QUIZ_TYPE_PUNCTUATION (quiz_punctuation_get_type ())
G_DECLARE_FINAL_TYPE (Punctuation, quiz_punctuation, QUIZ, PUNCTUATION, GOrmModels)

Punctuation        *quiz_punctuation_new (void);

/* Métodos Getters e Setters Públicos */

guint               quiz_punctuation_get_id         (Punctuation *self);
void                quiz_punctuation_set_id         (Punctuation *self,
                                                     guint        id);

const gchar        *quiz_punctuation_get_user_code  (Punctuation *self);
void                quiz_punctuation_set_user_code  (Punctuation *self,
                                                     const gchar *user_code);

const gchar        *quiz_punctuation_get_medal_code (Punctuation *self);
void                quiz_punctuation_set_medal_code (Punctuation *self,
                                                     const gchar *medal_code);

gint                quiz_punctuation_get_value      (Punctuation *self);
void                quiz_punctuation_set_value      (Punctuation *self,
                                                     gint         value);

gint                quiz_punctuation_get_total      (const gchar* author_uid,
                                                     const gchar* medal_code,
                                                     GOrmContext *context, GError **error);
G_END_DECLS

#endif /* QUIZ_PUNCTUATION_H */
