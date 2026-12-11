/* bible-tabpage-noteverse.h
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


#ifndef BIBLE_TABPAGE_NOTEVERSE_H
#define BIBLE_TABPAGE_NOTEVERSE_H

#include <libgorm.h>

#include <gtk/gtk.h>
#include <adwaita.h>

#include "../models/bibleVerse.h"
#include "../models/bibleVersion.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_TABPAGE_NOTEVERSE (bible_tabpage_noteverse_get_type ())
G_DECLARE_FINAL_TYPE (BibleTabPageNoteVerse, bible_tabpage_noteverse, BIBLE, TABPAGE_NOTEVERSE, GtkBox)

BibleTabPageNoteVerse *bible_tabpage_noteverse_new (guint bNumber, guint cNumber, guint vNumber, guint version_id);

BibleTabPageNoteVerse* bible_tabpage_noteverse_new_with_version (guint bNumber, guint cNumber, guint vNumber, Version *version);

void bible_tabpage_noteverse_set_text (BibleTabPageNoteVerse *self, const gchar *text);
void bible_tabpage_noteverse_append_text (BibleTabPageNoteVerse *self, const gchar *text);
void bible_tabpage_noteverse_prepend_text (BibleTabPageNoteVerse *self, const gchar *text);

/* Novo Getter e Setter para o Objeto Version */
void     bible_tabpage_noteverse_set_version (BibleTabPageNoteVerse *self, Version *version);
Version *bible_tabpage_noteverse_get_version (BibleTabPageNoteVerse *self);


AdwTabPage* bible_tabpage_noteverse_get_tab_page (BibleTabPageNoteVerse* self, AdwTabView *tab_view);

G_END_DECLS

#endif /* BIBLE_TABPAGE_NOTEVERSE_H */
