/* context.h
 *
 * Copyright 2026 Teofanes Paz
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#pragma once

#ifndef __CONTEXT_H__
#define __CONTEXT_H__

#include <glib-object.h>

#include "database.h"

G_BEGIN_DECLS

#define G_ORM_TYPE_CONTEXT (g_orm_context_get_type())
G_DECLARE_FINAL_TYPE(GOrmContext, g_orm_context, G_ORM, CONTEXT, GObject)


GOrmContext *g_orm_context_new(void);

void     g_orm_context_insert (GOrmContext *self, const gchar *key, gpointer value);
gpointer g_orm_context_get (GOrmContext *self, const gchar *key);

void
g_orm_context_add_database (GOrmContext *self, GOrmDatabase *db);
GOrmDatabase*
g_orm_context_get_database (GOrmContext *self);

void
g_orm_context_add_conn (GOrmContext *self, GdaConnection *conn);
GdaConnection*
g_orm_context_get_conn (GOrmContext *self);


GHashTable*
g_orm_context_get_dict (GOrmContext *self);

GHashTable*
g_orm_context_copy_dict (GOrmContext *self);

G_END_DECLS

#endif // __CONTEXT_H__
