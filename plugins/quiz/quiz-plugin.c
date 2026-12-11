/* quiz-plugin.c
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
#include <libpeas.h>

#include "tools/bible-module-plugin.h"
#include "quiz-window.h"
#include "quiz-card.h"

#define BIBLE_TYPE_QUIZ_PLUGIN (bible_quiz_plugin_get_type ())
G_DECLARE_FINAL_TYPE (BibleQuizPlugin, bible_quiz_plugin, BIBLE, QUIZ_PLUGIN, GObject)

struct _BibleQuizPlugin
{
  GObject      parent_instance;
  GOrmContext *context;
};

static void bible_module_plugin_iface_init (BibleModulePluginInterface *iface);

G_DEFINE_DYNAMIC_TYPE_EXTENDED (BibleQuizPlugin,
                                bible_quiz_plugin,
                                G_TYPE_OBJECT,
                                0,
                                G_IMPLEMENT_INTERFACE_DYNAMIC (BIBLE_TYPE_MODULE_PLUGIN,
                                                               bible_module_plugin_iface_init))

static const gchar *
quiz_plugin_get_title (BibleModulePlugin *plugin)
{
  return _("Test your knowledge");
}

static const gchar *
quiz_plugin_get_icon_name (BibleModulePlugin *plugin)
{
  return "dialog-question-symbolic";
}

static void
quiz_plugin_set_context (BibleModulePlugin *plugin,
                         GOrmContext       *context)
{
  BibleQuizPlugin *self = BIBLE_QUIZ_PLUGIN (plugin);
  g_set_object (&self->context, context);
}

static void
quiz_plugin_open_window (BibleModulePlugin *plugin,
                         GtkWindow         *parent_window)
{
  BibleQuizPlugin *self = BIBLE_QUIZ_PLUGIN (plugin);
  BibleQuizWindow *win;

  win = bible_quiz_window_new (parent_window, self->context);
  gtk_window_present (GTK_WINDOW (win));
}

static void
bible_module_plugin_iface_init (BibleModulePluginInterface *iface)
{
  iface->get_title = quiz_plugin_get_title;
  iface->get_icon_name = quiz_plugin_get_icon_name;
  iface->set_context = quiz_plugin_set_context;
  iface->open_window = quiz_plugin_open_window;
}

static void
bible_quiz_plugin_dispose (GObject *object)
{
  BibleQuizPlugin *self = BIBLE_QUIZ_PLUGIN (object);
  g_clear_object (&self->context);
  G_OBJECT_CLASS (bible_quiz_plugin_parent_class)->dispose (object);
}

static void
bible_quiz_plugin_class_init (BibleQuizPluginClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->dispose = bible_quiz_plugin_dispose;
}

static void
bible_quiz_plugin_class_finalize (BibleQuizPluginClass *klass)
{
}

static void
bible_quiz_plugin_init (BibleQuizPlugin *self)
{
}

G_MODULE_EXPORT void peas_register_types (PeasObjectModule *module);

G_MODULE_EXPORT void
peas_register_types (PeasObjectModule *module)
{
  quiz_card_register (G_TYPE_MODULE (module));
  bible_quiz_window_register (G_TYPE_MODULE (module));
  bible_quiz_plugin_register_type (G_TYPE_MODULE (module));

  peas_object_module_register_extension_type (module,
                                              BIBLE_TYPE_MODULE_PLUGIN,
                                              BIBLE_TYPE_QUIZ_PLUGIN);
}
