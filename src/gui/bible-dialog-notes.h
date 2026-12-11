/* bible-dialog-notes.h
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

#include <adwaita.h>

#include <libgorm.h>

#include "../models/bibleBook.h"
#include "../models/bibleVerse.h"
#include "../models/bibleVersion.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_DIALOG_NOTES (bible_dialog_notes_get_type())

G_DECLARE_FINAL_TYPE (BibleDialogNotes, bible_dialog_notes, BIBLE, DIALOG_NOTES, AdwDialog)

BibleDialogNotes*
bible_dialog_notes_new (Book *book, guint chapter, guint verse, GOrmContext *context);

void
bible_dialog_notes_set_context (BibleDialogNotes* dialog, GOrmContext *context);

void
bible_dialog_notes_set_verse_with_data (BibleDialogNotes* dialog, guint bNumber, guint cNumber, guint vNumber);

void
bible_dialog_notes_append_page_verse (BibleDialogNotes* dialog, Version *version);

void
bible_dialog_notes_populate_notes (BibleDialogNotes* dialog);

G_END_DECLS
