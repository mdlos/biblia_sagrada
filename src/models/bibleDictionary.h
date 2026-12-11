/* bibleDictionary.h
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

#ifndef BIBLE_DICTIONARY_H
#define BIBLE_DICTIONARY_H

#include <glib.h>

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_DICTIONARY (bible_dictionary_get_type ())

G_DECLARE_FINAL_TYPE (Dictionary, bible_dictionary, BIBLE, DICTIONARY, GOrmModels)

Dictionary *bible_dictionary_new            (void);

guint       bible_dictionary_get_id         (Dictionary  *self);
void        bible_dictionary_set_id         (Dictionary  *self,
                                             guint        id);

const gchar *bible_dictionary_get_locale     (Dictionary  *self);
void         bible_dictionary_set_locale     (Dictionary  *self,
                                              const gchar *locale);

const gchar *bible_dictionary_get_term      (Dictionary  *self);
void         bible_dictionary_set_term      (Dictionary  *self,
                                             const gchar *term);

const gchar *bible_dictionary_get_definition (Dictionary  *self);
void         bible_dictionary_set_definition (Dictionary  *self,
                                              const gchar *definition);

G_END_DECLS

#endif /* BIBLE_DICTIONARY_H */
