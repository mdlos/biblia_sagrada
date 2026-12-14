/* main.c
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

#include <gtk/gtk.h>
#include <glib/gi18n.h>

#include "gui/bible-application.h"

#include <libgda.h>
#include <gst/gst.h>

#include <locale.h>

int
main (int   argc,
      char *argv[])
{
  g_setenv ("WEBKIT_DISABLE_SANDBOX_THIS_IS_DANGEROUS", "1", TRUE);
  g_setenv ("WEBKIT_DISABLE_DMABUF_RENDERER", "1", TRUE);

  g_autoptr(BibleApplication) app = NULL;
  int ret;

#ifdef G_OS_WIN32
  setlocale(LC_ALL, "");
#endif

  bindtextdomain (GETTEXT_PACKAGE, LOCALEDIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);

  gst_init(&argc, &argv);
  gda_init ();

  app = bible_application_new (APPLICATION_ID, G_APPLICATION_HANDLES_OPEN);
  ret = g_application_run (G_APPLICATION (app), argc, argv);

  return ret;
}
