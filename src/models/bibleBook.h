/* bibleBook.h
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

#include <glib.h>
#include <gtk/gtk.h>

#include <gorm/models.h>


G_BEGIN_DECLS

#define BIBLE_TYPE_BOOK  (bible_book_get_type())
#define BIBLE_BOOK(inst) (G_TYPE_CHECK_INSTANCE_CAST ((inst), \
                          BIBLE_TYPE_BOOK, Book))
#define BIBLE_IS_BOOK(inst) (G_TYPE_CHECK_INSTANCE_TYPE ((inst), BIBLE_TYPE_BOOK))


G_DECLARE_FINAL_TYPE (Book, bible_book, BIBLE, G_ORM_MODELS, GOrmModels)

Book*
bible_book_new (void);
Book*
bible_book_new_with_search (guint bNumber,
                            const gchar *locale,
                            GOrmContext *context, GError **error);
guint
bible_book_get_id (Book *user);
void
bible_book_set_id (Book *user, guint id);


void
bible_book_set_locale (Book *ref, const gchar *locale);

gchar *
bible_book_get_locale (Book *ref);

guint
bible_book_get_bNumber (Book *user);
void
bible_book_set_bNumber (Book *user,
                        guint bNumber);
gchar*
bible_book_get_bName (Book *user);
void
bible_book_set_bName (Book *user, const gchar *bName);
gchar*
bible_book_get_bsName (Book *user);
void
bible_book_set_bsName (Book *user, const gchar *bsName);


guint64
bible_book_get_cCount (Book *book, GError **error, GOrmContext *context);

void
bible_book_gui_init (void);

GtkListItemFactory*
bible_book_list_get_factory (const gchar *search_view);
GListStore*
bible_book_get_objects (GPtrArray *refs);

G_END_DECLS
