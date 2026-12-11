/* dictionary-window.h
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

#pragma once

#include <adwaita.h>
#include <gorm/context.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_DICTIONARY_WINDOW (bible_dictionary_window_get_type ())
G_DECLARE_FINAL_TYPE (BibleDictionaryWindow, bible_dictionary_window, BIBLE, DICTIONARY_WINDOW, AdwWindow)

void                   bible_dictionary_window_register (GTypeModule *module);

BibleDictionaryWindow *bible_dictionary_window_new      (GtkWindow   *parent,
                                                         GOrmContext *context);

void                   bible_dictionary_window_set_terms (BibleDictionaryWindow *self,
                                                          const gchar* terms);
void                   bible_dictionary_window_search_and_navigate (BibleDictionaryWindow *self,
                                                                    const gchar *terms);


G_END_DECLS
