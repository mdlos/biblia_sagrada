/* import_export.h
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

#include <libgda/libgda.h>

#include "../context.h"
#include "../query.h"

G_BEGIN_DECLS

void
g_orm_import (GType object_type, gchar *file, GOrmContext *context, GError **error);
void
g_orm_import_forced_insert (GType object_type, gchar *file, gboolean forced, GOrmContext *context, GError **error);

void
g_orm_export (GType object_type, gchar *file, GPtrArray *objects, GError **error);
void
g_orm_export_with_query (GType object_type,
                         gchar *file, GOrmQuery *query,
                         GOrmContext *context, GError **error);

G_END_DECLS
