/* locale.h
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

#include "config.h"

#include <glib.h>

#include "../models/bibleVersion.h"

G_BEGIN_DECLS

gchar*
tools_locale_get_default (void);
gchar*
tools_locale_get_default_prefix (void);

guint    tools_locale_get_version_default           (void);
guint    tools_locale_get_version_default_or_ramdom (void);

Version* tools_locale_get_version_object            (gboolean read);


gchar* tools_get_locale_default (void);

gboolean tools_locale_validade (const gchar *locale_text);

G_END_DECLS
