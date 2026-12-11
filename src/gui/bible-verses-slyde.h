/* bible-verses-slyde.h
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


#include "bible-verses-carousel.h"

G_BEGIN_DECLS

#define BIBLE_TYPE_VERSES_SLYDE (bible_verses_slyde_get_type())

G_DECLARE_FINAL_TYPE (BibleVersesSlyde, bible_verses_slyde, BIBLE, VERSES_SLYDE, GtkBox)

BibleVersesSlyde*
bible_verses_slyde_new (BibleVersesCarousel *carousel, guint chapter, guint verse);

void
bible_verses_slyde_set_carousel ( BibleVersesSlyde* slyde,  BibleVersesCarousel *carousel);

guint
bible_verses_slyde_get_chapter (BibleVersesSlyde* slyde);
void
bible_verses_slyde_set_chapter ( BibleVersesSlyde* slyde,  guint chapter);

void
bible_verses_slyde_set_verses ( BibleVersesSlyde* slyde,  GPtrArray *verses);

void
bible_verses_slyde_insert_marker (BibleVersesSlyde* slyde, guint v_select);
void
bible_verses_slyde_drop_marker (BibleVersesSlyde* slyde, guint v_select);

G_END_DECLS
