/* context.c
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

#define G_LOG_DOMAIN "G_ORM_CONTEXT"

#include "context.h"

struct _GOrmContext {
  GObject parent_instance;
  GHashTable *table;
};

G_DEFINE_TYPE(GOrmContext, g_orm_context, G_TYPE_OBJECT)

static void
g_orm_context_finalize(GObject *object) {
  GOrmContext *self = G_ORM_CONTEXT (object);

  if (self->table) {
      g_hash_table_destroy(self->table);
  }
  G_OBJECT_CLASS(g_orm_context_parent_class)->finalize(object);
}

static void
g_orm_context_init(GOrmContext *self) {

  self->table = g_hash_table_new_full(g_str_hash,
                                      g_str_equal,
                                      g_free, g_object_unref);
}

static void g_orm_context_class_init(GOrmContextClass *klass) {
  GObjectClass *object_class = G_OBJECT_CLASS(klass);
  object_class->finalize = g_orm_context_finalize;
}

GOrmContext *g_orm_context_new(void) {
  return g_object_new(G_ORM_TYPE_CONTEXT, NULL);
}

void g_orm_context_insert (GOrmContext *self, const gchar *key, gpointer value) {
  g_return_if_fail(G_ORM_IS_CONTEXT(self));
  g_return_if_fail(key != NULL);

  g_hash_table_insert (self->table, g_strdup(key), value);
}

gpointer g_orm_context_get (GOrmContext *self, const gchar *key) {
  g_return_val_if_fail(G_ORM_IS_CONTEXT(self), NULL);
  g_return_val_if_fail(key != NULL, NULL);

  return g_hash_table_lookup(self->table, key);
}

void
g_orm_context_add_database (GOrmContext *self, GOrmDatabase *db){
  g_return_if_fail(G_ORM_IS_CONTEXT(self));

  g_orm_context_insert (self, "db", db);
}

/**
 * g_orm_context_get_database:
 * @self: a #GOrmContext
 *
 * Gets the database associated with the context.
 *
 * Returns: (transfer none) (nullable): the #GOrmDatabase, or %NULL if not found
 **/
GOrmDatabase*
g_orm_context_get_database (GOrmContext *self){
  gpointer db;
  g_return_val_if_fail(G_ORM_IS_CONTEXT(self), NULL);

  db = g_orm_context_get (self, "db");

  if (!db)
    return NULL;

  return G_ORM_DATABASE (db);
}

void
g_orm_context_add_conn (GOrmContext *self, GdaConnection *conn){
  g_return_if_fail(G_ORM_IS_CONTEXT(self));

  g_orm_context_insert (self, "conn", conn);
}

/**
 * g_orm_context_get_conn:
 * @self: a #GOrmContext
 *
 * Abre e retorna uma conexão ativa com o banco de dados.
 *
 * Returns: (transfer none): a #GdaConnection associated with this database.
 */
GdaConnection*
g_orm_context_get_conn (GOrmContext *self){
  gpointer conn;
  g_return_val_if_fail(G_ORM_IS_CONTEXT(self), NULL);

  conn = g_orm_context_get (self, "conn");

  if (!conn)
    return NULL;

  return GDA_CONNECTION (conn);
}

/**
 * g_orm_context_get_dict:
 * @self: a #GOrmContext
 *
 * Retrieves the internal dictionary table of the context.
 *
 * Returns: (transfer none) (element-type utf8 gpointer): the internal #GHashTable
 *   mapping string keys to their respective data pointers.
 **/
GHashTable*
g_orm_context_get_dict (GOrmContext *self){
  return self->table;
}

static void
copy_hashtable (gpointer key, gpointer value, gpointer user_data) {
  GHashTable *novo_mapa = (GHashTable *)user_data;

  gchar *novo_key = g_strdup ((const gchar *) key);

  if (value != NULL) {
    g_object_ref (G_OBJECT (value));
  }

  g_hash_table_insert (novo_mapa, novo_key, value);
}

/**
 * g_orm_context_copy_dict:
 * @self: a #GOrmContext
 *
 * Creates a deep copy of the internal dictionary table.
 *
 * Returns: (transfer full) (element-type utf8 GObject) (nullable): a newly
 *   allocated #GHashTable containing the copied data, or %NULL if @self is invalid.
 **/
GHashTable*
g_orm_context_copy_dict (GOrmContext *self){
  GHashTable* table;
  g_return_val_if_fail (G_ORM_IS_CONTEXT (self), NULL);

  table = g_hash_table_new_full(g_str_hash,
                                            g_str_equal,
                                            g_free, g_object_unref);

  g_hash_table_foreach(self->table, copy_hashtable, table);
  return table;
}
