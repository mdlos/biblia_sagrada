/* bible-module-plugin.c
 *
 * Copyright 2026 https://gitlab.com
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

#include "config.h"
#include <glib/gi18n.h>
#include <libpeas.h>

#include "bible-module-plugin.h"

#include "tools/database.h"
#include "tools/tools_context.h"

G_DEFINE_INTERFACE (BibleModulePlugin, bible_module_plugin, G_TYPE_OBJECT)

static void
bible_module_plugin_default_init (BibleModulePluginInterface *iface)
{
  /* Pode ser usado futuramente para registrar propriedades ou sinais na interface */
  /*
  g_object_interface_install_property (
    iface,
    g_param_spec_object ("plugin-info",
                         "Plugin Info",
                         "Informações do plugin fornecidas pelo libpeas",
                         PEAS_TYPE_PLUGIN_INFO,
                         G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));
  */
}

/**
 * bible_module_plugin_get_title:
 * @self: uma instância de #BibleModulePlugin
 *
 * Retorna o nome exibido no botão/card da tela inicial (ex: "Dicionário Bíblico").
 */
const gchar *
bible_module_plugin_get_title (BibleModulePlugin *self)
{
  BibleModulePluginInterface *iface;

  g_return_val_if_fail (BIBLE_IS_MODULE_PLUGIN (self), NULL);

  iface = BIBLE_MODULE_PLUGIN_GET_IFACE (self);
  if (iface->get_title != NULL)
    return iface->get_title (self);

  return _("Untitled module");
}

/**
 * bible_module_plugin_get_icon_name:
 * @self: uma instância de #BibleModulePlugin
 *
 * Retorna o nome do ícone simbólico usado no GtkGridView.
 */
const gchar *
bible_module_plugin_get_icon_name (BibleModulePlugin *self)
{
  BibleModulePluginInterface *iface;

  g_return_val_if_fail (BIBLE_IS_MODULE_PLUGIN (self), NULL);

  iface = BIBLE_MODULE_PLUGIN_GET_IFACE (self);
  if (iface->get_icon_name != NULL)
    return iface->get_icon_name (self);

  return "application-x-addon-symbolic";
}

/**
 * bible_module_plugin_set_context:
 * @self: uma instância de #BibleModulePlugin
 * @context: o #GOrmContext conectado ao banco de dados principal
 *
 * Entrega o controle do contexto do banco de dados para o plugin.
 */
void
bible_module_plugin_set_context (BibleModulePlugin *self,
                                 GOrmContext       *context)
{
  BibleModulePluginInterface *iface;

  g_return_if_fail (BIBLE_IS_MODULE_PLUGIN (self));
  g_return_if_fail (context != NULL);

  iface = BIBLE_MODULE_PLUGIN_GET_IFACE (self);
  if (iface->set_context != NULL)
    iface->set_context (self, context);
}

/**
 * bible_module_plugin_set_migrations:
 * @self: uma instância de #BibleModulePlugin
 * @db_current_version: a versão atual que vai ser processado
 *
 * Em cada @db_current_version o migrations core vai chamar esta função.
 *
 * Since: 0.2
 */
void
bible_module_plugin_actions_migrations (BibleModulePlugin *self,
                                        const gchar       *db_current_version)
{
  BibleModulePluginInterface *iface;

  g_return_if_fail (BIBLE_IS_MODULE_PLUGIN (self));

  iface = BIBLE_MODULE_PLUGIN_GET_IFACE (self);
  if (iface->migrations != NULL)
    iface->migrations (self, db_current_version);
  else {
    GOrmContext *context = tools_context_get_default ();

    PeasPluginInfo *info = g_object_get_data (G_OBJECT (self), "plugin-info");
    const gchar *data_dir = peas_plugin_info_get_data_dir (info);
    if (data_dir != NULL) {
      g_autofree gchar *xml_path = g_build_filename (data_dir, "migrations.xml", NULL);
      GError *error = NULL;

      /* Verifica se este diretório pertence ao módulo da instância atual */
      if (g_strrstr (data_dir, peas_plugin_info_get_module_name (info)) != NULL &&
          g_file_test (xml_path, G_FILE_TEST_EXISTS)) {
        if (!tools_database_run_xml_migration_version (xml_path,
                                                       db_current_version,
                                                       context,
                                                       &error)){
          g_warning ("Falha na migração padrão do plugin '%s' (v%s): %s",
                     peas_plugin_info_get_module_name (info),
                     db_current_version,
                     error->message);
          g_clear_error (&error);
        }
      }
    }
  }
}

/**
 * bible_module_plugin_open_window:
 * @self: uma instância de #BibleModulePlugin
 * @parent_window: a #GtkWindow principal (BibleWindow) para vincular transient-for
 *
 * Solicita que o plugin abra sua janela ou diálogo.
 */
void
bible_module_plugin_open_window (BibleModulePlugin *self,
                                 GtkWindow         *parent_window)
{
  BibleModulePluginInterface *iface;

  g_return_if_fail (BIBLE_IS_MODULE_PLUGIN (self));

  iface = BIBLE_MODULE_PLUGIN_GET_IFACE (self);
  if (iface->open_window != NULL)
    iface->open_window (self, parent_window);
}

/**
 * bible_module_plugin_search:
 * @self: uma instância de #BibleModulePlugin
 * @text: o Texto que precisa ser pesquisado no plugin
 *
 * Solicita que o plugin abra sua janela ou diálogo, com base ao texto enviado, ou tratamento do texto.
 *
 * Since: 0.2
 */
void
bible_module_plugin_search (BibleModulePlugin *self,
                            const gchar       *text)
{
  BibleModulePluginInterface *iface;

  g_return_if_fail (BIBLE_IS_MODULE_PLUGIN (self));

  iface = BIBLE_MODULE_PLUGIN_GET_IFACE (self);
  if (iface->search != NULL)
    iface->search (self, text);

  g_debug ("SEARCH IN PLUGIN: %s", text);
}

typedef struct {
  GtkTextView       *text_view;
  BibleModulePlugin *plugin;
} PluginSearchActionData;
static void plugin_search_action_data_free (gpointer data);
static void on_plugin_search_activated (GSimpleAction *action, GVariant *parameter, gpointer user_data);

static void
plugin_search_action_data_free (gpointer data)
{
  PluginSearchActionData *ctx = data;
  if (ctx != NULL) {
    g_clear_object (&ctx->plugin);
    g_free (ctx);
  }
}

static void
on_plugin_search_activated (GSimpleAction *action,
                            GVariant      *parameter,
                            gpointer       user_data)
{
  PluginSearchActionData *ctx = user_data;
  GtkTextBuffer *buffer = gtk_text_view_get_buffer (ctx->text_view);
  GtkTextIter start, end;

  if (gtk_text_buffer_get_selection_bounds (buffer, &start, &end)) {
    g_autofree gchar *selected_text = gtk_text_buffer_get_text (buffer, &start, &end, FALSE);

    /* Chama a função da sua interface BibleModulePlugin */
    bible_module_plugin_search (ctx->plugin, selected_text);
  }
}

/**
 * bible_module_plugin_setup_textview_menu:
 * @text_view: o #GtkTextView que receberá os itens de busca
 * @plugins_model: um #GListModel contendo instâncias de #BibleModulePlugin
 *
 * Configura dinamicamente o menu de contexto do @text_view com todos os
 * plugins carregados que implementam a interface de busca.
 */
void
bible_module_plugin_setup_textview_menu (GtkTextView *text_view,
                                         GListModel  *plugins_model)
{
  g_autoptr (GSimpleActionGroup) action_group = NULL;
  g_autoptr (GMenu) extra_menu = NULL;
  GtkTextBuffer *buffer;
  guint n_items;
  gboolean has_any_search_plugin = FALSE;

  g_return_if_fail (GTK_IS_TEXT_VIEW (text_view));
  g_return_if_fail (G_IS_LIST_MODEL (plugins_model));

  action_group = g_simple_action_group_new ();
  extra_menu   = g_menu_new ();
  buffer       = gtk_text_view_get_buffer (text_view);
  n_items      = g_list_model_get_n_items (plugins_model);

  for (guint i = 0; i < n_items; i++)
  {
    g_autoptr (GObject) item = g_list_model_get_item (plugins_model, i);

    BibleModulePlugin *plugin;
    BibleModulePluginInterface *iface;

    PeasPluginInfo *info;
    const gchar *module_name;

    g_autofree gchar *action_name = NULL;

    g_autoptr (GSimpleAction) action = NULL;
    PluginSearchActionData *ctx;

    const gchar *plugin_title;
    g_autofree gchar *menu_label = NULL;
    g_autofree gchar *detailed_action = NULL;
    if (!BIBLE_IS_MODULE_PLUGIN (item))
      continue;

    plugin = BIBLE_MODULE_PLUGIN (item);
    iface  = BIBLE_MODULE_PLUGIN_GET_IFACE (plugin);

    /* Ignora plugins que não implementam search (ex: quiz, navigating-3d) */
    if (iface->search == NULL)
      continue;

    /* Usa o module-name do libpeas para garantir um nome de ação único */
    info = g_object_get_data (G_OBJECT (plugin), "plugin-info");
    module_name = info ? peas_plugin_info_get_module_name (info) : NULL;

    if (module_name != NULL)
      action_name = g_strdup_printf ("search-%s", module_name);
    else
      action_name = g_strdup_printf ("search-plugin-%u", i);

    /* Cria a ação e vincula o contexto */
    action = g_simple_action_new (action_name, NULL);

    ctx = g_new0 (PluginSearchActionData, 1);
    ctx->text_view = text_view;
    ctx->plugin = g_object_ref (plugin);

    g_signal_connect_data (action,
                           "activate",
                           G_CALLBACK (on_plugin_search_activated),
                           ctx,
                           (GClosureNotify) plugin_search_action_data_free,
                           0);

    /* Desabilita o item do menu quando não há texto selecionado */
    g_object_bind_property (buffer, "has-selection",
                            action, "enabled",
                            G_BINDING_SYNC_CREATE);

    g_action_map_add_action (G_ACTION_MAP (action_group), G_ACTION (action));

    /* Cria o item no menu usando o título do próprio plugin */
    plugin_title    = bible_module_plugin_get_title (plugin);
    menu_label      = g_strdup_printf (_("Search in %s"), plugin_title);
    detailed_action = g_strdup_printf ("plugins.%s", action_name);

    g_menu_append (extra_menu, menu_label, detailed_action);
    has_any_search_plugin = TRUE;
  }

  if (has_any_search_plugin) {
    gtk_widget_insert_action_group (GTK_WIDGET (text_view),
                                    "plugins",
                                    G_ACTION_GROUP (action_group));
    gtk_text_view_set_extra_menu (text_view, G_MENU_MODEL (extra_menu));
  }
}
