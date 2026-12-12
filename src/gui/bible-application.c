/* bible-application.c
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
#include <locale.h>
#include <glib/gi18n.h>

#include <gorm/context.h>

#include "bible-preferences.h"
#include "bible-application.h"
#include "bible-window.h"

#include "users/bible-author-form.h"

#include "../tools/database.h"
#include "../tools/tools_locale.h"

#include "import_export/bible-import-export.h"

#ifndef IS_ANDROID
#include "../tools/bible-shell-search-provider.h"
#endif

#include <libpeas.h>
#include "../tools/bible-module-plugin.h"
#include "../models/models.h"

struct _BibleApplication
{
  AdwApplication parent_instance;
#ifndef IS_ANDROID
  BibleShellSearchProvider *search_provider;
#endif
  GOrmContext *context;
  gboolean update;

  GListStore *plugins_store;
};

G_DEFINE_FINAL_TYPE (BibleApplication, bible_application, ADW_TYPE_APPLICATION)

BibleApplication *
bible_application_new (const char        *application_id,
                       GApplicationFlags  flags)
{
  g_return_val_if_fail (application_id != NULL, NULL);

  return g_object_new (BIBLE_TYPE_APPLICATION,
                       "application-id", application_id,
                       "flags", flags,
                       "resource-base-path", APPLICATION_PATH,
                       NULL);
}

static void
bible_application_load_plugins (BibleApplication *self)
{
  PeasEngine *engine = peas_engine_get_default ();
  guint n_plugins;

  self->plugins_store = g_list_store_new (BIBLE_TYPE_MODULE_PLUGIN);
  peas_engine_add_search_path (engine, APPLICATION_PLUGINDIR, NULL);

  n_plugins = g_list_model_get_n_items (G_LIST_MODEL (engine));
  for (guint i = 0; i < n_plugins; i++) {
    g_autoptr (PeasPluginInfo) info = g_list_model_get_item (G_LIST_MODEL (engine), i);

    if (peas_engine_load_plugin (engine, info)){
      GObject *ext = peas_engine_create_extension (engine, info, BIBLE_TYPE_MODULE_PLUGIN, NULL);
      if (ext != NULL) {
        BibleModulePlugin *plugin = BIBLE_MODULE_PLUGIN (ext);

        g_object_set_data_full (G_OBJECT (plugin),
                                      "plugin-info",
                                      g_object_ref (info),
                                      g_object_unref);

        bible_module_plugin_set_context (plugin, self->context);
        g_list_store_append (self->plugins_store, plugin);
        g_object_unref (ext);
      }
    }
  }
}

typedef struct {
  gboolean is_search;
  gchar *book;          // Ex: "gen" ou "John"
  gint chapter;         // Ex: 1
  gint verse_start;     // Ex: 3
  gint verse_end;       // Ex: 5 (0 se não houver intervalo)
  gchar *version;       // Ex: "NVI", "KJV"
  gchar *search_text;   // Ex: "senhor"
  gchar *plugin;        // Ex: "dictionary"
} BibleUriData;

static void
bible_uri_data_free (BibleUriData *data)
{
  if (!data) return;
  g_free (data->book);
  g_free (data->version);
  g_free (data->search_text);
  g_free (data->plugin);
  g_free (data);
}

static BibleUriData *
parse_bible_uri (const gchar *uri_str, GError **error)
{
  g_autoptr(GUri) uri = g_uri_parse (uri_str, G_URI_FLAGS_PARSE_RELAXED, error);

  BibleUriData *data;
  const gchar *scheme;
  //const gchar *raw_host;
  const gchar *path;
  const gchar *query;

  g_autofree gchar *host = NULL;
  g_autofree gchar *ref_str = NULL;

  if (!uri)
    return NULL;

  data   = g_new0 (BibleUriData, 1);
  scheme = g_uri_get_scheme (uri);
  // raw_host   = g_uri_get_host (uri);
  path   = g_uri_get_path (uri);
  query  = g_uri_get_query (uri);

  // Converte Punycode (ex: "xn--gn-eja.1.6") de volta para UTF-8 ("gên.1.6")
  /*if (raw_host && *raw_host) {
    host = g_hostname_to_unicode (raw_host);
    if (!host)
      host = g_strdup (raw_host); // Fallback caso não seja um domínio válido
  }
  */

  // 1. Extrai Query Parameters (?q=senhor&version=NVI&plugin=dictionary)
  if (query && *query) {
    // Use G_URI_PARAMS_WWW_FORM para decodificar '+' e '%20' corretamente em textos com espaço/acento
    g_autoptr(GHashTable) params = g_uri_parse_params (query, -1, "&", G_URI_PARAMS_WWW_FORM, NULL);
    if (params) {
      const gchar *v_num;
      data->search_text = g_strdup (g_hash_table_lookup (params, "q"));
      data->version     = g_strdup (g_hash_table_lookup (params, "version"));
      data->plugin      = g_strdup (g_hash_table_lookup (params, "plugin"));

      v_num = g_hash_table_lookup (params, "vNumber");
      if (v_num)
        data->verse_start = atoi (v_num);
    }
  }

  // 2. Identifica se é uma busca (bible://search?...)
  if (g_strcmp0 (g_uri_get_host (uri), "search") == 0) {
    data->is_search = TRUE;
    return data;
  }

  // 3. Trata passagem bíblica
  // Suporta "bible://gen.1.3-5" (host = "gen.1.3-5")
  // ou "sword://KJV/John.3.16" (host = "KJV", path = "/John.3.16")

  if (g_strcmp0 (scheme, "sword") == 0 && path && strlen (path) > 1) {
    host = g_hostname_to_unicode (g_uri_get_host (uri));
    if (!data->version && host)
      data->version = g_strdup (host);
    ref_str = g_strdup (path + 1); // Remove a barra inicial '/'
  } else {//if (host)
    // ref_str = g_strdup (host);
    // Pega o trecho logo após "://" e antes de "?" ou "/"
    const gchar *after_scheme = strstr (uri_str, "://");
    if (after_scheme) {
      gsize len;
      g_autofree gchar *raw_ref = NULL;
      after_scheme += 3; // Pula "://"
      len = strcspn (after_scheme, "?/#");
      raw_ref = g_strndup (after_scheme, len);
      // Converte "G%C3%AAn.1.6" -> "Gên.1.6" mantendo o 'G' maiúsculo
      ref_str = g_uri_unescape_string (raw_ref, NULL);
    }
  }

  // Faz o split de "gen.1.3-5" -> ["gen", "1", "3-5"]
  if (ref_str) {
    g_auto(GStrv) parts = g_strsplit (ref_str, ".", 3);
    if (parts[0]) {
      data->book = g_strdup (parts[0]);
      if (parts[1]) {
        data->chapter = atoi (parts[1]);
        if (parts[2]) {
          g_auto(GStrv) verses = g_strsplit (parts[2], "-", 2);
          data->verse_start = atoi (verses[0]);
          if (verses[1])
            data->verse_end = atoi (verses[1]);
        }
      }
    }
  }

  return data;
}

static void
bible_application_activate (GApplication *app)
{
  GtkWindow *window;

  g_assert (BIBLE_IS_APPLICATION (app));

  window = gtk_application_get_active_window (GTK_APPLICATION (app));

  if (window == NULL)
	  window = g_object_new (BIBLE_TYPE_WINDOW,
	                         "application", app,
	                         NULL);

  if ( BIBLE_IS_WINDOW(window) ){
    if (!tools_database_caminho_db_final_test ()) {
      bible_window_update_database   (BIBLE_WINDOW (window));
    } else {
      bible_window_connection_open   (BIBLE_WINDOW (window));
      bible_window_populate_home     (BIBLE_WINDOW (window));
      bible_window_update_database   (BIBLE_WINDOW (window));
      bible_window_populate_desktop  (BIBLE_WINDOW (window));
    }
  }
  //else {
  // TODO caso sejá outra janela, o update precisa ser manual
  //}

  gtk_window_present (window);
}

static void
bible_application_startup (GApplication *application)
{
  char *locale_status;
  g_autofree gchar *tmp = tools_locale_get_default();
  g_autofree gchar *idioma_escolhido = NULL;

  GSettings *settings = g_settings_new (APPLICATION_ID);
  //GtkSettings *gtk_settings;
  gchar *scheme_val   = g_settings_get_string (settings, "color-scheme");
  AdwStyleManager *style_manager;

  G_APPLICATION_CLASS (bible_application_parent_class)->startup (application);

  if (strlen (tmp) == 2) {
    idioma_escolhido = g_strdup_printf ("%s_%c%c.UTF-8",
                                         tmp,
                                         g_ascii_toupper (tmp[0]),
                                         g_ascii_toupper (tmp[1]));
  } else if (g_str_has_suffix (tmp, ".utf8") || g_str_has_suffix (tmp, ".UTF-8")) {
    idioma_escolhido = g_strdup (tmp);
  } else {
    idioma_escolhido = g_strdup_printf ("%s.UTF-8", tmp);
  }

  #ifdef G_OS_WIN32
    g_message ("DEFINE LANG in %s", LOCALEDIR);
    g_setenv ("LANG", idioma_escolhido, TRUE);
    g_setenv ("LANGUAGE", tmp, TRUE);
  #endif

  // g_message ("LANG in %s", idioma_escolhido);

  locale_status = setlocale (LC_ALL, idioma_escolhido);
  if (locale_status == NULL) {
      g_warning ("Falha ao definir o locale para: %s. Tentando fallback...", idioma_escolhido);
      locale_status = setlocale (LC_ALL, tmp); // Tenta sem o sufixo .UTF-8
      if (locale_status == NULL)
        g_warning ("Falha ao definir o locale para: %s...", tmp);
  }

  bindtextdomain (GETTEXT_PACKAGE, LOCALEDIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);

  //g_setenv ("GTK_THEME", "", TRUE);
  style_manager = adw_style_manager_get_default ();
  //gtk_settings  = gtk_settings_get_default ();

  if (g_strcmp0 (scheme_val, "prefer-light") == 0) {
    adw_style_manager_set_color_scheme (style_manager, ADW_COLOR_SCHEME_FORCE_LIGHT);
    //g_object_set (gtk_settings, "gtk-theme-name", "Adwaita", "gtk-interface-color-scheme", "prefer-light", NULL);
  } else if (g_strcmp0 (scheme_val, "prefer-dark") == 0) {
    adw_style_manager_set_color_scheme (style_manager, ADW_COLOR_SCHEME_FORCE_DARK);
    //g_object_set (gtk_settings, "gtk-theme-name", "Adwaita-dark", "gtk-interface-color-scheme", "prefer-dark", NULL);
  } else {
    adw_style_manager_set_color_scheme (style_manager, ADW_COLOR_SCHEME_DEFAULT);
    // g_object_set (gtk_settings, "gtk-theme-name", "Adwaita", "gtk-interface-color-scheme", "default", NULL);
  }

  bible_application_load_plugins (BIBLE_APPLICATION (application));

  g_free (scheme_val);
  g_object_unref (settings);
}

static void
bible_application_open (GApplication  *app,
                        GFile        **files,
                        gint           n_files,
                        const gchar   *hint)
{
  // Garante que a janela principal esteja criada, conectada ao banco e visível
  // GtkWindow *window;
  //bible_application_activate (app);

  // window = gtk_application_get_active_window (GTK_APPLICATION (app));
  // preciso criar uma janela nova para cada arquivo .bible, assim como o url;

  if (!tools_database_caminho_db_final_test() && !bible_application_get_update ( BIBLE_APPLICATION(app) )){
    GError *error = NULL;
    bible_application_set_update(BIBLE_APPLICATION(app), TRUE);
    tools_database_update(NULL, &error);
    bible_application_set_update(BIBLE_APPLICATION(app), FALSE);
    if (error){
      g_warning ("Error ao Atualizar Banco de dados: %s", error->message);
      return;
    }
  }

  for (gint i = 0; i < n_files; i++) {
    g_autofree gchar *path = g_file_get_path (files[i]);

    if (path != NULL){
      BibleImportExport *window_ie;
      //char *contents = NULL;
      //gsize length = 0;

      window_ie = bible_import_export_new_by_import (ADW_APPLICATION (app), path);

      g_message ("Abrindo arquivo .bible: %s", path);

      gtk_window_present ( GTK_WINDOW (window_ie) );

      // FIXME validar o tamanho e se é o formato é correto...
      // Ex: bible_import_export_open_file (BIBLE_WINDOW (window), files[i]);
      //if (g_file_load_contents(files[i], NULL, &contents, &length, NULL, NULL)) {
      //  g_print("Conteúdo lido com sucesso (%zu bytes)\n", length);
      //  g_free(contents);
      //  // precisamos abrir uma nova janela do Import
      //}
    } else {
      // É um link/URI personalizado (ex: bible://search?q=senhor)
      // utilizar o formato https://standards.bible/standards/uusr/
      // ou também utilizar o formato sword 'sword://KJV/John.3.16'
      // ?version=NVI
      // tratar a URL exemplo: bible://gen.1.3-5
      // bsBook = gen; cNumber=1; fromvNumber = ...
      // caso o bible://search... ele aceite parametros... como text, version, vNumber, ..., ?plugin=dictionary

      g_autofree gchar *uri = g_file_get_uri (files[i]);
      g_autoptr(GError) parse_error = NULL;
      BibleUriData *uri_data = parse_bible_uri (uri, &parse_error);
      GtkWindow *window;

      if (!uri_data) {
        g_warning ("URI inválida '%s': %s", uri, parse_error->message);
        continue;
      }

      if (uri_data->is_search) {
        g_message ("Executando busca: texto='%s', versao='%s', plugin='%s'",
                   uri_data->search_text ? uri_data->search_text : "",
                   uri_data->version ? uri_data->version : "default",
                   uri_data->plugin ? uri_data->plugin : "none");

        if (uri_data->plugin == NULL || *uri_data->plugin == '\0') {
          /* Abre a aba de pesquisa nativa da BibleWindow */

          // Cria uma nova janela para o link (conforme sua regra de arquitetura)
          window = g_object_new (BIBLE_TYPE_WINDOW,
                                 "application", app,
                                 NULL);

          bible_window_reload (BIBLE_WINDOW (window));
          bible_window_open_search (BIBLE_WINDOW (window), uri_data->search_text);

          gtk_window_present (window);
        } else {
          BibleModulePlugin *plugin = bible_application_get_plugin_by_name (BIBLE_APPLICATION (app),
                                                                    uri_data->plugin);
          if (plugin != NULL)
            bible_module_plugin_search (plugin, uri_data->search_text);
          else
            g_warning ("Plugin '%s' não encontrado ou não está ativo.", uri_data->plugin);
        }
      } else if (uri_data->book != NULL) {
        g_message ("Navegando para: livro='%s', cap=%d, vers=%d-%d, versao='%s'",
                   uri_data->book,
                   uri_data->chapter,
                   uri_data->verse_start,
                   uri_data->verse_end,
                   uri_data->version ? uri_data->version : "default");

        // Cria uma nova janela para o link (conforme sua regra de arquitetura)
        window = g_object_new (BIBLE_TYPE_WINDOW,
                               "application", app,
                               NULL);

        bible_window_reload (BIBLE_WINDOW (window));

        bible_window_go_to_reference (BIBLE_WINDOW (window),
                                       uri_data->book,
                                       uri_data->chapter,
                                       uri_data->verse_start,
                                       uri_data->verse_end,
                                       uri_data->version);

        gtk_window_present (window);
      }
      bible_uri_data_free (uri_data);

    }
  }
}

#ifndef IS_ANDROID
static gboolean
bible_application_dbus_register (GApplication     *application,
                                 GDBusConnection  *connection,
                                 const gchar      *object_path,
                                 GError           **error)
{
  BibleApplication *self;
  g_autofree gchar *search_provider_path = NULL;

  self = BIBLE_APPLICATION (application);

  self->search_provider = bible_shell_search_provider_new ();

  if (!G_APPLICATION_CLASS (bible_application_parent_class)->dbus_register (application, connection, object_path, error))
    return FALSE;

  search_provider_path = g_strconcat (object_path, "/SearchProvider", NULL);

  if (!bible_shell_search_provider_dbus_export (self->search_provider, connection, search_provider_path, error))
    return FALSE;

  return TRUE;
}

static void
bible_application_dbus_unregister (GApplication    *application,
                                   GDBusConnection *connection,
                                   const gchar     *object_path)
{
  BibleApplication *self;
  g_autofree gchar *search_provider_path = NULL;

  self = BIBLE_APPLICATION (application);

  search_provider_path = g_strconcat (object_path, "/SearchProvider", NULL);
  bible_shell_search_provider_dbus_unexport (self->search_provider, connection, search_provider_path);

  G_APPLICATION_CLASS (bible_application_parent_class)->dbus_unregister (application, connection, object_path);
}
#endif

static void
bible_application_class_init (BibleApplicationClass *klass)
{
  GApplicationClass *app_class = G_APPLICATION_CLASS (klass);
  // GObjectClass *object_class = G_OBJECT_CLASS (klass);

  app_class->activate = bible_application_activate;
  app_class->startup  = bible_application_startup;
  app_class->open     = bible_application_open;
#ifndef IS_ANDROID
  app_class->dbus_register   = bible_application_dbus_register;
  app_class->dbus_unregister = bible_application_dbus_unregister;
#endif
  bible_init();
}

static void
bible_application_about_action (GSimpleAction *action,
                                GVariant      *parameter,
                                gpointer       user_data)
{
  static const char *developers[] = {
    "Marcio de Arruda Fonseca https://github.com/mdlos/biblia_sagrada",
    NULL
  };
  BibleApplication *self = user_data;
  GtkWindow *window = NULL;

  g_assert (BIBLE_IS_APPLICATION (self));

  window = gtk_application_get_active_window (GTK_APPLICATION (self));

  adw_show_about_dialog (GTK_WIDGET (window),
                         "application-name", _("Bible"),
                         "application-icon", APPLICATION_ID,
                         "developer-name", "https://gitlab.com", "Marcio de Arruda Fonseca (Versão pt_BR, Áudio Neural Piper TTS, 3D & Apócrifos)",
                         "translator-credits", "Marcio de Arruda Fonseca https://github.com/mdlos/biblia_sagrada",
                         "version", "0.3.0",
                         "developers", developers,
                         "support-url", "https://teofanesp12.gitlab.io/bible/home",//"help:" APPLICATION_ID,
                         "issue-url", "https://gitlab.com/teofanesp12/bible/issues",
                         "copyright", "© 2026 Marcio de Arruda Fonseca",
                         "license-type", GTK_LICENSE_LGPL_3_0,
                         NULL);
}

static void
bible_application_preferences_action (GSimpleAction *action,
                                      GVariant      *parameter,
                                      gpointer       user_data)
{
  BibleApplication *self = user_data;
  GtkWindow *window = NULL;
  //GSettings *settings = g_settings_new (APPLICATION_ID);
  AdwDialog *dialog;

  g_assert (BIBLE_IS_APPLICATION (self));

  window = gtk_application_get_active_window (GTK_APPLICATION (self));

  dialog = bible_preferences_dialog_new();

  adw_dialog_present (ADW_DIALOG (dialog), GTK_WIDGET (window));

  //g_object_unref (settings);
}

static void
bible_application_quit_action (GSimpleAction *action,
                               GVariant      *parameter,
                               gpointer       user_data)
{
  BibleApplication *self = user_data;

  g_assert (BIBLE_IS_APPLICATION (self));

  g_application_quit (G_APPLICATION (self));
}

static void
bible_application_user_action (GSimpleAction *action,
                               GVariant      *parameter,
                               gpointer       user_data)
{
  BibleApplication *self = user_data;
  GtkWindow *window = NULL;
  BibleAuthorForm *dialog;

  g_assert (BIBLE_IS_APPLICATION (self));

  window = gtk_application_get_active_window (GTK_APPLICATION (self));

  dialog = bible_author_form_new_with_default ();
  adw_dialog_present (ADW_DIALOG (dialog), GTK_WIDGET(window));
}

static void
bible_application_help_action (GSimpleAction *action,
                               GVariant      *parameter,
                               gpointer       user_data)
{
  BibleApplication *self = user_data;
  GtkWindow *window = NULL;
  GError *error = NULL;
  const char *help_uri;

  g_assert (BIBLE_IS_APPLICATION (self));
  window = gtk_application_get_active_window (GTK_APPLICATION (self));
  g_assert (window != NULL);

#if defined(G_OS_WIN32) || (defined(G_OS_UNIX) && defined(__APPLE__))
  // Plataformas sem Yelp nativo usam a Wiki do GitLab
  GtkUriLauncher *launcher = gtk_uri_launcher_new ("https://teofanesp12.gitlab.io/bible/home");
  gtk_uri_launcher_launch (launcher, window, NULL, NULL, NULL);
  g_object_unref (launcher);
#else
  // No Linux/Flatpak, força a inicialização do manipulador local (Yelp do Sandbox)
  help_uri = "help:" APPLICATION_ID;

  if (!g_app_info_launch_default_for_uri (help_uri, NULL, &error))
    {
      GtkUriLauncher *launcher;
      g_warning ("Não foi possível abrir o Yelp interno: %s. Tentando fallback Web...", error->message);
      g_clear_error (&error);

      // Fallback caso o ambiente de desenvolvimento esteja sem o Yelp
      help_uri = "https://gitlab.com/teofanesp12/bible/-/wikis/home";
      launcher = gtk_uri_launcher_new (help_uri);
      gtk_uri_launcher_launch (launcher, window, NULL, NULL, NULL);
      g_object_unref (launcher);
    }
#endif
}

static void
bible_application_import_export_action (GSimpleAction *action,
                                        GVariant     *parameter,
                                        gpointer      user_data)
{
  BibleApplication *self = BIBLE_APPLICATION (user_data);

  BibleImportExport *window_ie = bible_import_export_new ( ADW_APPLICATION (self) );

  gtk_window_present (GTK_WINDOW (window_ie));
}

static const GActionEntry app_actions[] = {
  { "quit", bible_application_quit_action },
  { "about", bible_application_about_action },
  { "help", bible_application_help_action },
  { "preferences", bible_application_preferences_action },
  { "user", bible_application_user_action },
  { "import-export", bible_application_import_export_action }
};

static void
bible_application_init (BibleApplication *self)
{
  self->context = g_orm_context_new ();
  tools_database_open_connection (self->context);

  g_action_map_add_action_entries (G_ACTION_MAP (self),
                                   app_actions,
                                   G_N_ELEMENTS (app_actions),
                                   self);
  gtk_application_set_accels_for_action (GTK_APPLICATION (self),
                                         "app.quit",
                                         (const char *[]) { "<control>q", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (self),
                                         "app.user",
                                         (const char *[]) { "<control>u", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (self),
                                         "app.preferences",
                                         (const char *[]) { "<control>comma", NULL });
  //gtk_application_set_accels_for_action (GTK_APPLICATION (self),
  //                                       "app.history",
  //                                       (const char *[]) { "<control>h", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (self),
                                         "app.about",
                                         (const char *[]) { "<control><alt>a", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (self),
                                         "app.help",
                                         (const char *[]) { "F1", NULL });
}

GOrmContext*
bible_application_get_context (BibleApplication *self){
  g_return_val_if_fail (self!=NULL, NULL);

  return self->context;
}

GListModel *
bible_application_get_plugins_model (BibleApplication *self)
{
  g_return_val_if_fail (BIBLE_IS_APPLICATION (self), NULL);
  return G_LIST_MODEL (self->plugins_store);
}

/**
 * bible_application_get_plugin_by_name:
 * @self: uma instância de #BibleApplication
 * @module_name: o nome do módulo no libpeas (ex: "dictionary")
 *
 * Retorna: (transfer none) (nullable): a instância de #BibleModulePlugin correspondente, ou %NULL.
 */
BibleModulePlugin *
bible_application_get_plugin_by_name (BibleApplication *self,
                                      const gchar      *module_name)
{
  guint n_items;

  g_return_val_if_fail (BIBLE_IS_APPLICATION (self), NULL);
  g_return_val_if_fail (module_name != NULL, NULL);

  if (self->plugins_store == NULL)
    return NULL;

  n_items = g_list_model_get_n_items (G_LIST_MODEL (self->plugins_store));
  for (guint i = 0; i < n_items; i++)
    {
      g_autoptr (BibleModulePlugin) plugin = g_list_model_get_item (G_LIST_MODEL (self->plugins_store), i);
      PeasPluginInfo *info = g_object_get_data (G_OBJECT (plugin), "plugin-info");

      if (info != NULL && g_strcmp0 (peas_plugin_info_get_module_name (info), module_name) == 0)
        return plugin; /* Retorna referência emprestada (transfer none), pois o store mantém o ref */
    }

  return NULL;
}

void
bible_application_set_update (BibleApplication *self, gboolean update){
  g_return_if_fail (self!=NULL);
  self->update = update;
}

gboolean
bible_application_get_update (BibleApplication *self){
  g_return_val_if_fail (self!=NULL, FALSE);
  return self->update;
}
