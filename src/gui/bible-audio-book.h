/* bible-audio-book.h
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

#include "../models/bibleBook.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_AUDIO_BOOK (bible_audio_book_get_type ())
G_DECLARE_FINAL_TYPE (BibleAudioBook, bible_audio_book, BIBLE, AUDIO_BOOK, AdwBin)

GtkWidget *bible_audio_book_new (void);

void
bible_audio_book_set_book (BibleAudioBook *audiobook, Book *book);

void
bible_audio_book_set_chapter (BibleAudioBook *audiobook, gint chapter);

GtkButton*
bible_audio_book_get_btn_play_pause (BibleAudioBook *audiobook);

void
bible_audio_book_action_play_pause (BibleAudioBook *self);

G_END_DECLS
