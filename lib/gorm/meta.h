/* meta.c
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
#ifndef __G_ORM_META_H__
#define __G_ORM_META_H__

#include <glib-object.h>

G_BEGIN_DECLS

#define G_ORM_TYPE_META (g_orm_meta_get_type())
G_DECLARE_FINAL_TYPE(GOrmMeta, g_orm_meta, G_ORM, META, GObject)

/* Construtor */
GOrmMeta *g_orm_meta_new(void);

/* Getters e Setters */
const gchar *g_orm_meta_get_table_name(GOrmMeta *self);
void         g_orm_meta_set_table_name(GOrmMeta *self, const gchar *table_name);

const gchar *g_orm_meta_get_order_by(GOrmMeta *self);
void         g_orm_meta_set_order_by(GOrmMeta *self, const gchar *order_by);

const gchar *g_orm_meta_get_primary_key(GOrmMeta *self);
void         g_orm_meta_set_primary_key(GOrmMeta *self, const gchar *primary_key);


void
g_orm_meta_add_foreign_key (GOrmMeta *self, const gchar *column_name, GType object_type);
GType
g_orm_meta_get_foreign_key (GOrmMeta *self, const gchar *column_name);

G_END_DECLS

#endif /* __G_ORM_META_H__ */
