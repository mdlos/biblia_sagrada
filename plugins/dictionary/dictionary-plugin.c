/* dictionary-plugin.c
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

#include <glib/gi18n.h>
#include <adwaita.h>
#include <libpeas.h>
#include <gorm/context.h>
#include <gorm/query.h>
#include <gorm/models.h>

/* Inclua o cabeçalho da interface que criamos no projeto principal */
#include "tools/bible-module-plugin.h"
#include "dictionary-window.h"

#define BIBLE_TYPE_DICTIONARY_PLUGIN (bible_dictionary_plugin_get_type ())
G_DECLARE_FINAL_TYPE (BibleDictionaryPlugin, bible_dictionary_plugin, BIBLE, DICTIONARY_PLUGIN, GObject)

struct _BibleDictionaryPlugin
{
  GObject      parent_instance;
  GOrmContext *context;
};

static void bible_module_plugin_iface_init (BibleModulePluginInterface *iface);

G_DEFINE_DYNAMIC_TYPE_EXTENDED (BibleDictionaryPlugin,
                                bible_dictionary_plugin,
                                G_TYPE_OBJECT,
                                0,
                                G_IMPLEMENT_INTERFACE_DYNAMIC (BIBLE_TYPE_MODULE_PLUGIN,
                                                               bible_module_plugin_iface_init))

/* --- Implementação dos métodos da Interface --- */

static const gchar *
dictionary_plugin_get_title (BibleModulePlugin *plugin)
{
  return _("Bible Dictionary");
}

static const gchar *
dictionary_plugin_get_icon_name (BibleModulePlugin *plugin)
{
  return "accessories-dictionary-symbolic";
}

static void
dictionary_plugin_set_context (BibleModulePlugin *plugin,
                               GOrmContext       *context)
{
  BibleDictionaryPlugin *self = BIBLE_DICTIONARY_PLUGIN (plugin);
  g_set_object (&self->context, context);
}

static void
dictionary_plugin_open_window (BibleModulePlugin *plugin,
                               GtkWindow         *parent_window)
{
  BibleDictionaryPlugin *self = BIBLE_DICTIONARY_PLUGIN (plugin);
  BibleDictionaryWindow *win;

  win = bible_dictionary_window_new (parent_window, self->context);
  gtk_window_present (GTK_WINDOW (win));
}

static void
dictionary_plugin_search (BibleModulePlugin *plugin,
                          const gchar       *text)
{
  BibleDictionaryPlugin *self = BIBLE_DICTIONARY_PLUGIN (plugin);
  GApplication *app = g_application_get_default ();

  BibleDictionaryWindow *win;
  GtkWindow *active_win;

  g_return_if_fail (self->context!=NULL);

  active_win = gtk_application_get_active_window (GTK_APPLICATION (app));

  if (BIBLE_IS_DICTIONARY_WINDOW (active_win)){
    win = BIBLE_DICTIONARY_WINDOW (gtk_application_get_active_window (GTK_APPLICATION (app)));
  } else {
    win = bible_dictionary_window_new (NULL, self->context);
  }

  bible_dictionary_window_search_and_navigate (win, text);
  gtk_window_present (GTK_WINDOW (win));
}

static void
bible_module_plugin_iface_init (BibleModulePluginInterface *iface)
{
  iface->get_title     = dictionary_plugin_get_title;
  iface->get_icon_name = dictionary_plugin_get_icon_name;
  iface->set_context   = dictionary_plugin_set_context;
  iface->open_window   = dictionary_plugin_open_window;
  iface->search        = dictionary_plugin_search;
}

/* --- Ciclo de Vida do GObject Dinâmico --- */

static void
bible_dictionary_plugin_dispose (GObject *object)
{
  BibleDictionaryPlugin *self = BIBLE_DICTIONARY_PLUGIN (object);
  g_clear_object (&self->context);
  G_OBJECT_CLASS (bible_dictionary_plugin_parent_class)->dispose (object);
}

static void
bible_dictionary_plugin_class_init (BibleDictionaryPluginClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->dispose = bible_dictionary_plugin_dispose;
}

static void
bible_dictionary_plugin_class_finalize (BibleDictionaryPluginClass *klass)
{
}

static void
bible_dictionary_plugin_init (BibleDictionaryPlugin *self)
{
}

/* --- Ponto de entrada obrigatório para o libpeas --- */
G_MODULE_EXPORT void peas_register_types (PeasObjectModule *module);

G_MODULE_EXPORT void
peas_register_types (PeasObjectModule *module)
{
  bible_dictionary_window_register (G_TYPE_MODULE (module));
  bible_dictionary_plugin_register_type (G_TYPE_MODULE (module));

  peas_object_module_register_extension_type (module,
                                              BIBLE_TYPE_MODULE_PLUGIN,
                                              BIBLE_TYPE_DICTIONARY_PLUGIN);
}

