/* bible-module-plugin.h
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

#include <glib-object.h>
#include <gtk/gtk.h>
#include <gorm/context.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_MODULE_PLUGIN (bible_module_plugin_get_type ())
G_DECLARE_INTERFACE (BibleModulePlugin, bible_module_plugin, BIBLE, MODULE_PLUGIN, GObject)

struct _BibleModulePluginInterface
{
  GTypeInterface parent_iface;

  /* Metadados para exibir o módulo no GtkGridView */
  const gchar * (*get_title)     (BibleModulePlugin *self);
  const gchar * (*get_icon_name) (BibleModulePlugin *self);

  /* Injeção do contexto do banco de dados */
  void          (*set_context)   (BibleModulePlugin *self,
                                  GOrmContext       *context);
  void          (*migrations)    (BibleModulePlugin *self,
                                  const gchar       *db_current_version);

  /* Ação principal ao clicar no card do módulo */
  void          (*open_window)   (BibleModulePlugin *self,
                                  GtkWindow         *parent_window);
  void          (*search)        (BibleModulePlugin *self,
                                  const gchar       *text);
};

const gchar * bible_module_plugin_get_title     (BibleModulePlugin *self);
const gchar * bible_module_plugin_get_icon_name (BibleModulePlugin *self);
void          bible_module_plugin_set_context   (BibleModulePlugin *self,
                                                 GOrmContext       *context);
void          bible_module_plugin_open_window   (BibleModulePlugin *self,
                                                 GtkWindow         *parent_window);
void          bible_module_plugin_search        (BibleModulePlugin *self,
                                                 const gchar       *text);

void          bible_module_plugin_actions_migrations (BibleModulePlugin *self,
                                                      const gchar       *db_current_version);


void          bible_module_plugin_setup_textview_menu (GtkTextView *text_view,
                                                       GListModel  *plugins_model);

G_END_DECLS
