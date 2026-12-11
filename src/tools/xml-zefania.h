/* xml-zefania.h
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

#ifndef __ZEFANIA_FILE_H__
#define __ZEFANIA_FILE_H__

#include "../models/bibleVersion.h"
#include "../models/bibleAuthorNote.h"

#include <glib.h>

G_BEGIN_DECLS


#define ZEFANIA_TYPE_FILE (zefania_file_get_type())
G_DECLARE_FINAL_TYPE (ZefaniaFile, zefania_file, ZEFANIA, FILE, GObject)

/* Métodos Públicos */
ZefaniaFile *zefania_file_new          (const gchar *filename);
gboolean     zefania_file_open         (ZefaniaFile *self, GError **error);
gchar       *zefania_file_get_metadata (ZefaniaFile *self, const gchar *expression);


Version     *zefania_file_get_version       (ZefaniaFile *zfile, gboolean forced);
GPtrArray   *zefania_file_load_bible_books  (ZefaniaFile *zfile, const gchar *locale);
void         zefania_file_save_bible_verses (ZefaniaFile  *zfile,
                                             AuthorNote   *author,
                                             gboolean     overwrite,
                                             gboolean     commit,
                                             GOrmContext  *context,
                                             GError       **error);

void         zefania_file_populate_author (ZefaniaFile *zfile, AuthorNote *author);


GPtrArray *zefania_file_load_audiobooks (ZefaniaFile *zfile);
gboolean   zefania_file_download_audiobook (const gchar     *url,
                                            const gchar     *bname,
                                            guint           cNumber,
                                            const gchar     *locale,
                                            GError          **error);

void zefania_file_close (ZefaniaFile *self);

void zefania_file_parser_init    (void);
void zefania_file_parser_cleanup (void);

G_END_DECLS

#endif /* __ZEFANIA_FILE_H__ */
