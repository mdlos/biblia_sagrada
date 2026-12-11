/* quizMedal.h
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

#ifndef QUIZ_MEDAL_H
#define QUIZ_MEDAL_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define QUIZ_TYPE_MEDAL (quiz_medal_get_type ())

G_DECLARE_FINAL_TYPE (Medal, quiz_medal, QUIZ, MEDAL, GOrmModels)

/* --- Construtor --- */
Medal       *quiz_medal_new            (void);
Medal       *quiz_medal_new_with_data  (gchar       *locale,
                                        gchar       *code,
                                        GOrmContext *context, GError **error);

/* --- Métodos Públicos: Getters e Setters --- */

guint        quiz_medal_get_id         (Medal       *self);
void         quiz_medal_set_id         (Medal       *self,
                                        guint        id);

const gchar *quiz_medal_get_name       (Medal       *self);
void         quiz_medal_set_name       (Medal       *self,
                                        const gchar *name);

const gchar *quiz_medal_get_code       (Medal       *self);
void         quiz_medal_set_code       (Medal       *self,
                                        const gchar *code);

const gchar *quiz_medal_get_icone      (Medal       *self);
void         quiz_medal_set_icone      (Medal       *self,
                                        const gchar *icone);

guint        quiz_medal_get_talents    (Medal       *self);
void         quiz_medal_set_talents    (Medal       *self,
                                        guint        talents);

const gchar *quiz_medal_get_locale      (Medal       *self);
void         quiz_medal_set_locale      (Medal       *self,
                                        const gchar *locale);

G_END_DECLS

#endif /* QUIZ_MEDAL_H */
