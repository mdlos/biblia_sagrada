/* bible-shell-search-provider.h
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

#ifndef BIBLE_SHELL_SEARCH_PROVIDER_H
#define BIBLE_SHELL_SEARCH_PROVIDER_H

#include <glib-object.h>
#include <gio/gio.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_SHELL_SEARCH_PROVIDER (bible_shell_search_provider_get_type())

G_DECLARE_FINAL_TYPE (BibleShellSearchProvider, bible_shell_search_provider, BIBLE, SHELL_SEARCH_PROVIDER, GObject)

BibleShellSearchProvider* bible_shell_search_provider_new           (void);

gboolean                  bible_shell_search_provider_dbus_export   (BibleShellSearchProvider *search_provider,
                                                                     GDBusConnection         *connection,
                                                                     const gchar             *object_path,
                                                                     GError                 **error);

void                      bible_shell_search_provider_dbus_unexport (BibleShellSearchProvider *search_provider,
                                                                     GDBusConnection         *connection,
                                                                     const gchar             *object_path);

G_END_DECLS

#endif /* BIBLE_SHELL_SEARCH_PROVIDER_H */
