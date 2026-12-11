/* timeline-plugin.c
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
 * along with this program.  If not, see <https://gnu.org>.
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 */

#include <glib/gi18n.h>
#include <libpeas.h>

#include "tools/bible-module-plugin.h"
#include "timeline-window.h"
#include "timeline-widget.h"

#define BIBLE_TYPE_TIMELINE_PLUGIN (bible_timeline_plugin_get_type ())
G_DECLARE_FINAL_TYPE (BibleTimelinePlugin, bible_timeline_plugin, BIBLE, TIMELINE_PLUGIN, GObject)

struct _BibleTimelinePlugin
{
  GObject      parent_instance;
  GOrmContext *context;
};

static void bible_module_plugin_iface_init (BibleModulePluginInterface *iface);

G_DEFINE_DYNAMIC_TYPE_EXTENDED (BibleTimelinePlugin,
                                bible_timeline_plugin,
                                G_TYPE_OBJECT,
                                0,
                                G_IMPLEMENT_INTERFACE_DYNAMIC (BIBLE_TYPE_MODULE_PLUGIN,
                                                               bible_module_plugin_iface_init))

static const gchar *
timeline_plugin_get_title (BibleModulePlugin *plugin)
{
  return _("Timeline");
}

static const gchar *
timeline_plugin_get_icon_name (BibleModulePlugin *plugin)
{
  return "timeline-chart-gantt-symbolic";
}

static void
timeline_plugin_set_context (BibleModulePlugin *plugin,
                             GOrmContext       *context)
{
  BibleTimelinePlugin *self = BIBLE_TIMELINE_PLUGIN (plugin);
  g_set_object (&self->context, context);
}

static void
timeline_plugin_open_window (BibleModulePlugin *plugin,
                             GtkWindow         *parent_window)
{
  BibleTimelinePlugin *self = BIBLE_TIMELINE_PLUGIN (plugin);
  BibleTimelineWindow *win;

  win = bible_timeline_window_new (parent_window, self->context);
  gtk_window_present (GTK_WINDOW (win));
}

static void
bible_module_plugin_iface_init (BibleModulePluginInterface *iface)
{
  iface->get_title = timeline_plugin_get_title;
  iface->get_icon_name = timeline_plugin_get_icon_name;
  iface->set_context = timeline_plugin_set_context;
  iface->open_window = timeline_plugin_open_window;
}

static void
bible_timeline_plugin_dispose (GObject *object)
{
  BibleTimelinePlugin *self = BIBLE_TIMELINE_PLUGIN (object);
  g_clear_object (&self->context);
  G_OBJECT_CLASS (bible_timeline_plugin_parent_class)->dispose (object);
}

static void
bible_timeline_plugin_class_init (BibleTimelinePluginClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->dispose = bible_timeline_plugin_dispose;
}

static void
bible_timeline_plugin_class_finalize (BibleTimelinePluginClass *klass)
{
}

static void
bible_timeline_plugin_init (BibleTimelinePlugin *self)
{
}

G_MODULE_EXPORT void peas_register_types (PeasObjectModule *module);

G_MODULE_EXPORT void
peas_register_types (PeasObjectModule *module)
{
  /* Garante que os tipos internos do plugin sejam registrados no sistema de tipos */
  g_type_ensure (BIBLE_TYPE_TIMELINE_WIDGET);
  g_type_ensure (BIBLE_TYPE_TIMELINE_WINDOW);

  bible_timeline_plugin_register_type (G_TYPE_MODULE (module));

  peas_object_module_register_extension_type (module,
                                              BIBLE_TYPE_MODULE_PLUGIN,
                                              BIBLE_TYPE_TIMELINE_PLUGIN);
}
