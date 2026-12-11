/* bible-card.h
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
#include <glib/gi18n.h>

#include "../models/biblePromises.h"

#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_CARD (bible_card_get_type())

G_DECLARE_FINAL_TYPE (BibleCard, bible_card, BIBLE, CARD, AdwBin)


void
bible_card_set_promises (BibleCard *self,
                         Promises *promises,
                         gchar *locale, GOrmContext *context, GError **error);
void
bible_card_set_book (BibleCard *card, Book *book);

void bible_card_populate_tag (BibleCard *card, GOrmContext *context, GError **error);

G_END_DECLS
