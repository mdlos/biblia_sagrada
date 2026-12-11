/* bible-verses-carousel.h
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
#include "../models/bibleBook.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_VERSES_CAROUSEL (bible_verses_carousel_get_type())

G_DECLARE_FINAL_TYPE (BibleVersesCarousel, bible_verses_carousel, BIBLE, CAROUSEL, GObject)

BibleVersesCarousel*
bible_verses_carousel_new (Book *book, guint chapter, guint verse, GOrmContext *context);

void
bible_verses_carousel_append (BibleVersesCarousel *carousel);

void
bible_verses_carousel_prepend (BibleVersesCarousel *carousel);


guint
bible_verses_carousel_get_limit (BibleVersesCarousel *carousel);
Book*
bible_verses_carousel_get_book (BibleVersesCarousel *carousel);
void bible_verses_carousel_set_book (BibleVersesCarousel *carousel, Book *book);
GOrmContext*
bible_verses_carousel_get_context (BibleVersesCarousel *carousel);

GtkWidget*
bible_verses_carousel_create_slyde_by_verse (BibleVersesCarousel *carousel, guint chapter, guint verse, GOrmContext *context);

GtkWidget*
bible_verses_carousel_get_widget (BibleVersesCarousel *carousel);


void
bible_verses_carousel_action_next (BibleVersesCarousel *carousel);

void
bible_verses_carousel_action_previus (BibleVersesCarousel *carousel);

G_END_DECLS
