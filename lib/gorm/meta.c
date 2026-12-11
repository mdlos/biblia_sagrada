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

#define G_LOG_DOMAIN "G_ORM_META"

#include "meta.h"

struct _GOrmMeta {
  GObject parent_instance;

  gchar *table_name;
  gchar *order_by;

  gchar *primary_key;
  GHashTable *foreign_keys;
};

G_DEFINE_TYPE(GOrmMeta, g_orm_meta, G_TYPE_OBJECT)

/* Inicialização da classe (Configura o destrutor finalize) */
static void
g_orm_meta_finalize(GObject *object) {
  GOrmMeta *self = G_ORM_META(object);

  /* Libera a memória das strings com segurança */
  g_free(self->table_name);
  g_free(self->order_by);
  g_free(self->primary_key);

  if (self->foreign_keys) {
    g_hash_table_destroy(self->foreign_keys);
  }

  G_OBJECT_CLASS(g_orm_meta_parent_class)->finalize(object);
}

static void
g_orm_meta_class_init(GOrmMetaClass *klass) {
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    object_class->finalize = g_orm_meta_finalize;
}

/* Inicialização da instância (Valores padrão) */
static void
g_orm_meta_init(GOrmMeta *self) {
  self->table_name = NULL;
  self->order_by = NULL;
  self->primary_key = NULL;
  self->foreign_keys = NULL;
}

/**
 * g_orm_meta_new:
 *
 * Creates a new #GOrmMeta instance.
 *
 * This object is used to store immutable metadata for model classes,
 * such as the database table name, primary key fields, and other
 * structural definitions that are set only once.
 *
 * Returns: (transfer full): a newly allocated #GOrmMeta configuration object.
 */
GOrmMeta *
g_orm_meta_new(void) {
  return g_object_new(G_ORM_TYPE_META, NULL);
}

/**
 * g_orm_meta_get_table_name:
 * @self: a #GOrmMeta instance.
 *
 * Retrieves the database table name configured in the metadata.
 *
 * Returns: (transfer none) (nullable): the table name string,
 * or %NULL if no table name has been set or if it is empty.
 * The returned string is owned by @self and must not be modified or freed.
 */
const gchar *
g_orm_meta_get_table_name (GOrmMeta *self) {
  g_return_val_if_fail(G_ORM_IS_META(self), NULL);
  // g_type_name(object_type);
  if (self->table_name == NULL || *self->table_name == '\0')
    return NULL;
  return self->table_name;
}

/**
 * g_orm_meta_set_table_name:
 * @self: a #GOrmMeta instance.
 * @table_name: (nullable): the name of the database table, or %NULL.
 *
 * Sets the database table name for the metadata configuration.
 *
 * The string provided in @table_name is duplicated internally using g_strdup(),
 * so the caller retains ownership of the original pointer and can free it
 * safely after this call.
 */
void
g_orm_meta_set_table_name(GOrmMeta *self, const gchar *table_name) {
  g_return_if_fail(G_ORM_IS_META(self));

  if (self->table_name)
    g_free(self->table_name);

  self->table_name = g_strdup(table_name);
}

/**
 * g_orm_meta_get_order_by:
 * @self: a #GOrmMeta instance.
 *
 * Retrieves the default SQL "ORDER BY" clause configured in the metadata.
 *
 * Returns: (transfer none) (nullable): the order by clause string,
 * or %NULL if no default sorting has been defined. The returned string
 * is owned by @self and must not be modified or freed.
 */
const gchar *
g_orm_meta_get_order_by(GOrmMeta *self) {
    g_return_val_if_fail(G_ORM_IS_META(self), NULL);
    return self->order_by;
}

/**
 * g_orm_meta_set_order_by:
 * @self: a #GOrmMeta instance.
 * @order_by: (nullable): the SQL "ORDER BY" clause expression, or %NULL.
 *
 * Sets the default sorting criteria for the database queries.
 *
 * Any previously assigned order by clause is automatically freed. The string
 * provided in @order_by is duplicated internally using g_strdup(), so the
 * caller retains ownership of the original pointer.
 */
void
g_orm_meta_set_order_by(GOrmMeta *self, const gchar *order_by) {
    g_return_if_fail(G_ORM_IS_META(self));
    g_free(self->order_by);
    self->order_by = g_strdup(order_by);
}

/**
 * g_orm_meta_get_primary_key:
 * @self: a #GOrmMeta instance.
 *
 * Retrieves the primary key field name configured in the metadata.
 *
 * If no explicit primary key has been set, this function defaults to
 * returning "id".
 *
 * Returns: (transfer none): the primary key field name string.
 * The returned string is owned by @self or is a static literal,
 * and must not be modified or freed.
 */
const gchar *
g_orm_meta_get_primary_key(GOrmMeta *self) {
  g_return_val_if_fail(G_ORM_IS_META(self), NULL);
  if (!self->primary_key)
    return "id";
  return self->primary_key;
}

/**
 * g_orm_meta_set_primary_key:
 * @self: a #GOrmMeta instance.
 * @primary_key: (nullable): the name of the primary key field, or %NULL.
 *
 * Sets the primary key field name for the metadata configuration.
 *
 * Any previously assigned primary key is automatically freed. The string
 * provided in @primary_key is duplicated internally, so the caller retains
 * ownership of the original pointer.
 */
void
g_orm_meta_set_primary_key (GOrmMeta *self, const gchar *primary_key) {
  g_return_if_fail(G_ORM_IS_META(self));

  if (self->primary_key)
    g_free(self->primary_key);

  self->primary_key = g_strdup(primary_key);
}

void
g_orm_meta_add_foreign_key (GOrmMeta *self, const gchar *column_name, GType object_type)
{
  if (self->foreign_keys==NULL){
    self->foreign_keys = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
  }
  g_hash_table_insert (self->foreign_keys, g_strdup (column_name), GSIZE_TO_POINTER (object_type));
}

GType
g_orm_meta_get_foreign_key (GOrmMeta *self, const gchar *column_name)
{
  gpointer value;
  g_return_val_if_fail(G_ORM_IS_META(self), G_TYPE_NONE);

  if (self->foreign_keys == NULL)
    return G_TYPE_NONE;

  /* Recupera o ponteiro armazenado e reconverte de volta para o inteiro GType original */
  if (!g_hash_table_lookup_extended (self->foreign_keys, column_name, NULL, &value))
    return G_TYPE_NONE;

  return (GType) GPOINTER_TO_SIZE (value);
}
