/* database.h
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

#include "../gui/bible-application.h"
#include "../gui/bible-window.h"

#include <glib.h>
#include <gtk/gtk.h>

#include <gorm/database.h>
#include <gorm/context.h>

G_BEGIN_DECLS


gchar*
tools_database_get_caminho_db_original (void);
gchar*
tools_database_get_caminho_db_final (void);
gboolean
tools_database_caminho_db_final_test (void);

void
tools_database_update (gpointer task_data, GError **error);
//GOrmDatabase*
//tools_database_load (GError **error);


void
tools_database_progress (BibleWindow *window,
                         GtkWidget *barra_de_progresso,
                         GtkWidget *box_content);

void
tools_database_open_connection (GOrmContext *context);

gboolean tools_database_run_xml_migration_version (const gchar   *xml_path,
                                                   const gchar   *target_version,
                                                   GOrmContext   *context,
                                                   GError       **error);

G_END_DECLS
