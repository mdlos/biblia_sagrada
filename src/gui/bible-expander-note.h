/* bible-expander-note.h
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

#include "../models/bibleNote.h"
#include "../models/bibleAuthorNote.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_EXPANDER_NOTE (bible_expander_note_get_type())

G_DECLARE_FINAL_TYPE (BibleExpanderNote, bible_expander_note, BIBLE, EXPANDER_NOTE, AdwExpanderRow)

BibleExpanderNote* bible_expander_note_new (void);

void bible_expander_note_set_note (BibleExpanderNote *expander, Note *note);

void bible_expander_note_set_note_with_data (BibleExpanderNote *expander,
                                             guint bNumber, guint cNumber, guint vNumber);

void bible_expander_note_set_author (BibleExpanderNote *expander,
                                     AuthorNote        *author);
void bible_expander_note_set_author_uid (BibleExpanderNote *expander, const gchar* author_uid);

void bible_expander_note_action_save (BibleExpanderNote *expander);

G_END_DECLS
