/* tools_ie_zip.h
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

#include <libgorm.h>

G_BEGIN_DECLS


void g_rmdir_force (const gchar *caminho_pasta);

gchar*
tools_ie_backup_get_dir (void);

GListStore *tools_ie_backup_preload_import (const gchar *name_file, GError **error);
GListStore *tools_ie_backup_preload_export (const gchar *name_file, GError **error);

gboolean
tools_ie_import (GType object_type, gchar *dir, GOrmContext *context, GError **error);
gboolean
tools_ie_import_forced_insert (GType object_type, gchar *dir, gboolean forced, GOrmContext *context, GError **error);
gboolean
tools_ie_backup_import (const gchar *name_file, GOrmContext *context, GError **error);
gboolean
tools_ie_backup_export (const gchar *name_file, GOrmContext *context, GError **error);

void tools_ie_backup_import_by_story (GListStore *store, const gchar *name_file, gpointer ui_window, GOrmContext *context, GError **error);
void tools_ie_backup_export_by_story (GListStore *store, const gchar *name_file, gpointer ui_window, GOrmContext *context, GError **error);

GListStore *tools_ie_backup_reorder (GListStore *store);

void tools_ie_backup_import_onclick_item (gpointer item, gpointer ie_pointer);

G_END_DECLS
