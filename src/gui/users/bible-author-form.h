/* bible-author-form.h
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
#include "../models/bibleAuthorNote.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_AUTHOR_FORM (bible_author_form_get_type())

G_DECLARE_FINAL_TYPE (BibleAuthorForm, bible_author_form, BIBLE, AUTHOR_FORM, AdwDialog)


BibleAuthorForm* bible_author_form_new (void);
BibleAuthorForm* bible_author_form_new_with_default (void);

void bible_author_form_read (BibleAuthorForm* self);
void bible_author_form_save (BibleAuthorForm* self);

void bible_author_form_set_author (BibleAuthorForm* self, AuthorNote *author);

G_END_DECLS
