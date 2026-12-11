/* bible-window.h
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
#include <libgorm.h>

#include "../models/bibleBook.h"
#include "../models/bibleRefs.h"

#include "bible-audio-book.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_WINDOW (bible_window_get_type())

G_DECLARE_FINAL_TYPE (BibleWindow, bible_window, BIBLE, WINDOW, AdwApplicationWindow)

void
bible_window_update_database (BibleWindow *self);
void
bible_window_connection_open (BibleWindow *self);

void
bible_window_populate_home (BibleWindow *self);
void
bible_window_populate_desktop (BibleWindow *self);


GOrmContext*
bible_window_get_context (BibleWindow *window);

AdwNavigationView*
bible_window_get_nav_view (BibleWindow *window);
GtkBox*
bible_window_get_box_reading_content (BibleWindow *window);
AdwViewStack*
bible_window_get_view_stack (BibleWindow *window);
BibleAudioBook*
bible_window_get_audiobook (BibleWindow *window);


void bible_window_reload (BibleWindow *self);

void bible_window_open_verses (BibleWindow *window, Book *book, guint chapter, guint verse);
void bible_window_open_search (BibleWindow *window, const gchar *terms);
void bible_window_go_to_reference (BibleWindow *window,
                                   const gchar *bsBook,
                                   guint cNumber,
                                   guint fromvNumber,
                                   guint tovNumber,
                                   const gchar *version_code);

G_END_DECLS
