/* navigating-3d-plugin.c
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

#include "config.h"
#include <glib/gi18n.h>
#include <libpeas.h>
#include <adwaita.h>
#include "tools/bible-module-plugin.h"

#if HAVE_WEBKIT
#include <webkit/webkit.h>
#endif

#define NAVIGATING_TYPE_3D_PLUGIN (navigating_3d_plugin_get_type ())
G_DECLARE_FINAL_TYPE (Navigating3dPlugin, navigating_3d_plugin, NAVIGATING, 3D_PLUGIN, GObject)

struct _Navigating3dPlugin
{
  GObject parent_instance;
};

static void bible_module_plugin_iface_init (BibleModulePluginInterface *iface);

G_DEFINE_DYNAMIC_TYPE_EXTENDED (Navigating3dPlugin,
                                navigating_3d_plugin,
                                G_TYPE_OBJECT,
                                G_TYPE_FLAG_FINAL,
                                G_IMPLEMENT_INTERFACE_DYNAMIC (BIBLE_TYPE_MODULE_PLUGIN,
                                                               bible_module_plugin_iface_init))

static const gchar *
navigating_3d_plugin_get_title (BibleModulePlugin *self)
{
  return _("Navigating through biblical locations");
}

static const gchar *
navigating_3d_plugin_get_icon_name (BibleModulePlugin *self)
{
  return "navigation-world-symbolic";
}

static void
navigating_3d_plugin_set_context (BibleModulePlugin *self,
                                  GOrmContext       *context)
{
  /* Este módulo não precisa consultar o banco de dados principal */
}

#if HAVE_WEBKIT
/*
static void
on_bible_3d_uri_scheme_request (WebKitURISchemeRequest *request,
                                gpointer                user_data)
{
  g_autofree gchar *html_path = NULL;
  g_autoptr(GFile) file = NULL;
  g_autoptr(GFileInputStream) stream = NULL;
  g_autoptr(GError) error = NULL;

  html_path = g_build_filename (APPLICATION_DATADIR, "plugins", "navigating-3d", "index.html", NULL);
  file = g_file_new_for_path (html_path);
  stream = g_file_read (file, NULL, &error);

  if (stream != NULL)
    {
      webkit_uri_scheme_request_finish (request, G_INPUT_STREAM (stream), -1, "text/html");
    }
  else
    {
      webkit_uri_scheme_request_finish_error (request, error);
    }
}
*/

static gboolean
on_window_close_request (GtkWindow *window,
                         gpointer   user_data)
{
  WebKitWebView *webview = WEBKIT_WEB_VIEW (user_data);
  WebKitNetworkSession *session;
  WebKitWebsiteDataManager *data_manager;

  if (webview != NULL)
    {
      /* Interrompe o carregamento e descarta a cena WebGL */
      webkit_web_view_stop_loading (webview);
      webkit_web_view_load_uri (webview, "about:blank");

      /* Limpa todos os dados em memória e cache da sessão (API WebKitGTK 6.0) */
      session = webkit_web_view_get_network_session (webview);
      if (session != NULL)
        {
          data_manager = webkit_network_session_get_website_data_manager (session);
          if (data_manager != NULL)
            {
              webkit_website_data_manager_clear (data_manager,
                                                 WEBKIT_WEBSITE_DATA_ALL,
                                                 0,
                                                 NULL,
                                                 NULL,
                                                 NULL);
            }
        }

      /* Encerra o WebKitWebProcess associado para devolver a RAM ao sistema */
      webkit_web_view_terminate_web_process (webview);
    }

  /* Permite que a AdwWindow continue seu fechamento e destruição */
  return FALSE;
}
#endif

static void
navigating_3d_plugin_open_window (BibleModulePlugin *self,
                                  GtkWindow         *parent_window)
{
  AdwWindow *window;
  AdwToolbarView *toolbar_view;
  AdwHeaderBar *header_bar;

  window = ADW_WINDOW (adw_window_new ());
  gtk_window_set_application (GTK_WINDOW(window), GTK_APPLICATION(g_application_get_default ()));
  gtk_window_set_title (GTK_WINDOW (window), _("Navigating through biblical locations"));
  gtk_window_set_default_size (GTK_WINDOW (window), 800, 800);

  if (parent_window != NULL)
    gtk_window_set_transient_for (GTK_WINDOW (window), parent_window);

  toolbar_view = ADW_TOOLBAR_VIEW (adw_toolbar_view_new ());
  header_bar = ADW_HEADER_BAR (adw_header_bar_new ());
  adw_toolbar_view_add_top_bar (toolbar_view, GTK_WIDGET (header_bar));

#if HAVE_WEBKIT
  {
    WebKitWebView *webview;
    WebKitWebContext *context;
    WebKitSettings *settings;
    g_autofree gchar *html_path = NULL;
    g_autofree gchar *uri = NULL;

    context = webkit_web_context_get_default ();
    webkit_web_context_set_cache_model (context, WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER);

    {
      WebKitNetworkSession *eph = webkit_network_session_new_ephemeral ();
      webview = WEBKIT_WEB_VIEW (g_object_new (WEBKIT_TYPE_WEB_VIEW, "network-session", eph, NULL));
      g_object_unref (eph);
    }
    settings = webkit_web_view_get_settings (webview);

    webkit_settings_set_enable_webgl (settings, TRUE);
    // webkit_settings_set_enable_developer_extras (settings, FALSE);
    webkit_settings_set_hardware_acceleration_policy (
        settings, WEBKIT_HARDWARE_ACCELERATION_POLICY_ALWAYS);

    g_signal_connect (window, "close-request", G_CALLBACK (on_window_close_request), webview);


    html_path = g_build_filename (APPLICATION_DATADIR, "plugins", "navigating-3d", "index.html", NULL);
    uri = g_strdup_printf ("file://%s", html_path);

    webkit_web_view_load_uri (webview, uri);
    adw_toolbar_view_set_content (toolbar_view, GTK_WIDGET (webview));
    gtk_widget_grab_focus (GTK_WIDGET (webview));
  }
#else
  {
    AdwStatusPage *status = ADW_STATUS_PAGE (adw_status_page_new ());
    adw_status_page_set_title (status, _("WebKit não disponível"));
    adw_toolbar_view_set_content (toolbar_view, GTK_WIDGET (status));
  }
#endif

  adw_window_set_content (window, GTK_WIDGET (toolbar_view));
  gtk_window_present (GTK_WINDOW (window));
}

static void
bible_module_plugin_iface_init (BibleModulePluginInterface *iface)
{
  iface->get_title = navigating_3d_plugin_get_title;
  iface->get_icon_name = navigating_3d_plugin_get_icon_name;
  iface->set_context = navigating_3d_plugin_set_context;
  iface->open_window = navigating_3d_plugin_open_window;
}

static void
navigating_3d_plugin_class_init (Navigating3dPluginClass *klass)
{
}

static void
navigating_3d_plugin_init (Navigating3dPlugin *self)
{
}

static void
navigating_3d_plugin_class_finalize (Navigating3dPluginClass *klass)
{
}

G_MODULE_EXPORT void peas_register_types (PeasObjectModule *module);

G_MODULE_EXPORT void
peas_register_types (PeasObjectModule *module)
{
  navigating_3d_plugin_register_type (G_TYPE_MODULE (module));

  peas_object_module_register_extension_type (module,
                                              BIBLE_TYPE_MODULE_PLUGIN,
                                              NAVIGATING_TYPE_3D_PLUGIN);
}
