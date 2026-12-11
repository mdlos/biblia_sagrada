/* bible-import-export.h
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

#ifndef BIBLE_IMPORT_EXPORT_H
#define BIBLE_IMPORT_EXPORT_H

G_BEGIN_DECLS

#define BIBLE_TYPE_IMPORT_EXPORT (bible_import_export_get_type ())

G_DECLARE_FINAL_TYPE (BibleImportExport, bible_import_export, BIBLE, IMPORT_EXPORT, AdwApplicationWindow)

BibleImportExport *bible_import_export_new           (AdwApplication *app);
BibleImportExport *bible_import_export_new_by_import (AdwApplication *app, const gchar *path);
BibleImportExport *bible_import_export_new_by_export (AdwApplication *app, const gchar *path);
void               bible_import_export_nav_import_push_by_tag (BibleImportExport *self, const gchar *tag);
void               bible_import_export_page_form_zefania_set_data (BibleImportExport *self, GObject *data);

void bible_import_export_set_loading       (BibleImportExport *self, gboolean loading);
void bible_import_export_update_progress   (BibleImportExport *self, double fraction);
void bible_import_export_show_notification (BibleImportExport *self, const char *message);

void bible_import_export_set_path          (BibleImportExport *self, const gchar *path);

G_END_DECLS

#endif /* BIBLE_IMPORT_EXPORT_H */
