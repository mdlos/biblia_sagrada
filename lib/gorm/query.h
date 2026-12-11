/* query.h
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

#ifndef __G_ORM_QUERY_H__
#define __G_ORM_QUERY_H__

#include <glib-object.h>
#include <libgda.h>

G_BEGIN_DECLS

#define G_ORM_TYPE_QUERY (g_orm_query_get_type ())
G_DECLARE_FINAL_TYPE (GOrmQuery, g_orm_query, G_ORM, QUERY, GObject)

// Definição de operadores lógicos como strings para o builder
#define G_ORM_OPERATOR_AND "AND"
#define G_ORM_OPERATOR_OR  "OR"

GOrmQuery *  g_orm_query_new           (void);
GOrmQuery *  g_orm_query_new_with_base (const gchar *sql);

GOrmQuery *  g_orm_query_filter    (GOrmQuery   *query,
                                    const gchar *first_property_name,
                                    ...);
GOrmQuery*
g_orm_query_subquery (GOrmQuery   *query,
                      const gchar *property_name,
                      const gchar *operator,
                      GOrmQuery   *subquery);

gchar *      g_orm_query_to_string (GOrmQuery   *query);

/* Getters e Setters para 'limit' */
guint64      g_orm_query_get_limit    (GOrmQuery   *query);
void         g_orm_query_set_limit    (GOrmQuery   *query,
                                       guint64      limit);

/* Getters e Setters para 'order_by' */
const gchar *g_orm_query_get_order_by (GOrmQuery   *query);
void         g_orm_query_set_order_by (GOrmQuery   *query,
                                       const gchar *order_by);

/* Getters e Setters para 'page' */
guint64
g_orm_query_get_page (GOrmQuery *query);
void
g_orm_query_set_page (GOrmQuery *query, guint64 page);

const gchar *
g_orm_query_get_between (GOrmQuery *query);
void
g_orm_query_set_between (GOrmQuery *query, const gchar *between);

void
g_orm_query_set_params_populate (GOrmQuery *query, GdaSet *params);// TODO create GdaSet in GORM

gboolean
g_orm_query_is_where (GOrmQuery *query);

G_END_DECLS

#endif /* __G_ORM_QUERY_H__ */
