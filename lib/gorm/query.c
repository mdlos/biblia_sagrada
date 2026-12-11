/* query.c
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

#define G_LOG_DOMAIN "G_ORM_QUERY"

#include "query.h"
#include <glib.h>

#include <libgda.h>

struct _GOrmQuery {
  /*< private >*/
  GObject parent_instance;

  guint64       limit;
  guint64       page;
  gchar*        order_by;
  gchar*        between;
  GStrvBuilder *sql;

  GHashTable   *values;

  guint64 len;
  gboolean is_subquery;
};

G_DEFINE_TYPE (GOrmQuery, g_orm_query, G_TYPE_OBJECT)

static void
_free_gvalue_in_hash (gpointer data)
{
  GValue *val = (GValue *) data;
  if (val) {
    g_value_unset (val);
    g_free (val);
  }
}

/* Inicialização da Classe (Configura o Destrutor) */
static void
g_orm_query_finalize (GObject *object)
{
  GOrmQuery *self = G_ORM_QUERY (object);

  g_free (self->order_by);
  g_free (self->between);

  if (self->sql) {
    g_strv_builder_unref (self->sql);
  }

  if (self->values) {
    g_hash_table_destroy (self->values);
  }

  G_OBJECT_CLASS (g_orm_query_parent_class)->finalize (object);
}

static void
g_orm_query_class_init (GOrmQueryClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->finalize = g_orm_query_finalize;
}

/* Inicialização da Instância (Construtor interno) */
static void
g_orm_query_init (GOrmQuery *self)
{
  // Instancia o construtor de strings
  self->sql = g_strv_builder_new ();
  self->limit = 0;
  self->order_by = NULL;
  self->between = NULL;
  self->len = 0;
  self->page = 0;
  self->values = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, _free_gvalue_in_hash);
}

/* API Pública: Cria uma nova instância */

/**
 * g_orm_query_new:
 *
 * Creates a new #GOrmQuery instance.
 *
 * This function initializes an empty query structure, typically used for
 * standard automated model filtering and CRUD operations.
 *
 * Returns: (transfer full): a newly allocated #GOrmQuery. Free with g_object_unref().
 */
GOrmQuery *
g_orm_query_new (void)
{
  return g_object_new (G_ORM_TYPE_QUERY, NULL);
}

/**
 * g_orm_query_new_with_base:
 * @sql: a raw SQL query fragment string to start with
 *
 * Creates a new #GOrmQuery instance pre-initialized with a raw SQL base string.
 *
 * This function is primarily designed for generating complex expressions or
 * subqueries (e.g., "SELECT column FROM table WHERE"). It automatically sets
 * an internal flag flagging this query as a subquery, allowing subsequent
 * filter calls to append their condition blocks seamlessly without injecting
 * a leading relational operator prematurely.
 *
 * Returns: (transfer full) (nullable): a newly allocated #GOrmQuery, or %NULL
 *   if @sql is invalid. Free with g_object_unref().
 *
 * Since: 0.1.2
 */
GOrmQuery *
g_orm_query_new_with_base (const gchar *sql)
{
  GOrmQuery *self;

  g_return_val_if_fail (sql != NULL, NULL);

  self = g_object_new (G_ORM_TYPE_QUERY, NULL);

  /* Adiciona a string base no builder interno */
  g_strv_builder_add (self->sql, sql);

  /* Incrementa o contador interno do seu ORM para registrar o elemento */
  self->len += 1;

  self->is_subquery = TRUE;

  return self;
}

/**
 * g_orm_query_filter:
 * @query: a #GOrmQuery
 * @first_property_name: the name of the first property to filter by
 * @...: a %NULL-terminated variable argument list consisting of a relational
 *   operator (const gchar *), a value pointer (#GValue *), and an optional
 *   logical operator (const gchar *).
 *
 * Filters the query by constructing SQL clauses dynamically.
 *
 * This function accepts a variable number of arguments to append a filter
 * condition to the query. The arguments after @first_property_name must follow
 * the order: a relational operator string (e.g., "=", "LIKE"), a pointer to a
 * #GValue representing the comparison value, and optionally a logical operator
 * string (e.g., G_ORM_OPERATOR_OR). The list must be terminated by %NULL.
 *
 * Returns: (transfer none): the same #GOrmQuery instance passed in @query.
 **/
GOrmQuery*
g_orm_query_filter (GOrmQuery* query, const gchar *first_property_name, ...){
  const gchar *op;
  GValue *value;
  const gchar *logical_op;
  va_list args;
  const gchar *prop = first_property_name;

  gchar *placeholder = NULL;
  GValue *value_copy;

  g_return_val_if_fail (G_IS_OBJECT (query), NULL);
  g_return_val_if_fail (prop != NULL, query);

  va_start (args, first_property_name);

  // 1. Ler o operador relacional (ex: "=", "LIKE", ">")
  op = va_arg (args, const gchar *);
  if (!op) {
    va_end (args);
    return query;
  }

  // 2. Ler o valor da propriedade (ex: "12", "teste")
  value = va_arg(args, GValue*);
  if (!value) {
    va_end (args);
    return query;
  }

  // 3. Verificar se existe um operador lógico subsequente (ex: G_ORM_OPERATOR_OR)
  // Se o próximo argumento for NULL, significa que é uma cláusula isolada.
  logical_op = va_arg (args, const gchar *);

  // Se houver um operador lógico, adicionamos ele antes (caso já existam itens no SQL)
  // Ou guardamos a lógica de junção conforme a arquitetura do seu ORM.
  if (query->len != 0) {
    if (query->is_subquery) {
      query->is_subquery = FALSE; /* Desativa para os próximos filtros funcionarem normal */
    } else {
      if (logical_op != NULL) {
        g_strv_builder_add (query->sql, logical_op);
        query->len += 1;
      } else {
        g_strv_builder_add (query->sql, G_ORM_OPERATOR_AND);
        query->len += 1;
      }
    }
  }

  // 4. Adicionar os componentes da query ao GStrvBuilder
  g_strv_builder_add (query->sql, prop);
  g_strv_builder_add (query->sql, op);
  switch (G_VALUE_TYPE (value)) {
    case G_TYPE_INT:
      placeholder = g_strdup_printf ("##%s::int", prop);
      break;
    case G_TYPE_STRING:
      placeholder = g_strdup_printf ("##%s::string", prop);
      break;
    case G_TYPE_BOOLEAN:
      placeholder = g_strdup_printf ("##%s::boolean", prop);
      break;
    default:
      placeholder = g_strdup_printf ("##%s::string", prop);
      break;
  }
  g_strv_builder_add (query->sql, placeholder);
  g_free (placeholder);
  query->len += 3;

  value_copy = g_new0 (GValue, 1);
  g_value_init (value_copy, G_VALUE_TYPE (value));
  g_value_copy (value, value_copy);

  g_hash_table_insert (query->values, g_strdup (prop), value_copy);

  va_end (args);
  return query;
}

/*
 g_orm_query_subquery:
 @query: a #GOrmQuery
 @property_name: o nome da propriedade da tabela principal (ex: "id")
 @operator: o operador relacional de conjunto (ex: "IN", "NOT IN")
 @subquery_sql: a string SQL completa da subquery (ex: "SELECT tag_id FROM m2m_promises_tags WHERE promise_id = ##promise_id")
 @subquery_prop_name: o nome fictício ou real para mapear o valor na HashTable (ex: "promise_id")
 @value: o #GValue que alimenta a condição da subquery
  Adiciona uma subquery injetando o valor de forma segura na HashTable do ORM.

GOrmQuery*
g_orm_query_subquery (GOrmQuery   *query,
                      const gchar *property_name,
                      const gchar *operator,
                      const gchar *subquery_sql,
                      const gchar *subquery_prop_name,
                      GValue      *value)
{
  GValue *value_copy;
  gchar *placeholder = NULL;
  gchar *full_subquery_clause = NULL;

  g_return_val_if_fail (G_IS_OBJECT (query), NULL);
  g_return_val_if_fail (property_name != NULL, query);
  g_return_val_if_fail (operator != NULL, query);
  g_return_val_if_fail (subquery_sql != NULL, query);
  g_return_val_if_fail (subquery_prop_name != NULL, query);
  g_return_val_if_fail (value != NULL, query);

  // 1. Trata o operador lógico implícito (AND padrão)
  if (query->len != 0) {
    g_strv_builder_add (query->sql, G_ORM_OPERATOR_AND);
    query->len += 1;
  }

  // 2. Gera o placeholder tipado baseado no GType do GValue recebido
  switch (G_VALUE_TYPE (value)) {
    case G_TYPE_INT:
    case G_TYPE_UINT:
      placeholder = g_strdup_printf ("##%s::int", subquery_prop_name);
      break;
    case G_TYPE_STRING:
      placeholder = g_strdup_printf ("##%s::string", subquery_prop_name);
      break;
    case G_TYPE_BOOLEAN:
      placeholder = g_strdup_printf ("##%s::boolean", subquery_prop_name);
      break;
    default:
      placeholder = g_strdup_printf ("##%s::string", subquery_prop_name);
      break;
  }

  // 3. Monta a cláusula da subquery injetando o placeholder gerado
  full_subquery_clause = g_strdup_printf ("(%s%s)", subquery_sql, placeholder);
  g_free (placeholder);

  // 4. Adiciona os componentes estruturados no construtor de strings do SQL
  g_strv_builder_add (query->sql, property_name);
  g_strv_builder_add (query->sql, operator);
  g_strv_builder_add (query->sql, full_subquery_clause);
  g_free (full_subquery_clause);

  query->len += 3;

  // 5. Clona o GValue e insere na HashTable usando o subquery_prop_name como chave limpa
  value_copy = g_new0 (GValue, 1);
  g_value_init (value_copy, G_VALUE_TYPE (value));
  g_value_copy (value, value_copy);

  g_hash_table_insert (query->values, g_strdup (subquery_prop_name), value_copy);

  return query;
}
*/

/**
 * g_orm_query_subquery:
 * @query: a #GOrmQuery representing the main outer query
 * @property_name: the name of the main table property/column to filter by (e.g., "id")
 * @operator: the relational set operator to use (e.g., "IN", "NOT IN")
 * @subquery: a #GOrmQuery representing the inner nested query expressions
 *
 * Embeds a structured subquery inside the main query.
 *
 * This function extracts the raw SQL generated by the @subquery instance, wraps
 * it within parenthesis, and appends it to the @query statement using the provided
 * relational @operator.
 *
 * It automatically performs a deep merge of the internal parameters hash map,
 * transferring copies of all mapped #GValue parameters from the inner scope
 * directly to the main query context.
 *
 * Note: This function does not take ownership of @subquery. Callers using manual
 * memory management are responsible for unreferencing it via g_object_unref(),
 * or managing its lifecycle automatically using g_autoptr().
 *
 * Returns: (transfer none): the same #GOrmQuery instance passed in @query.
 *
 * Since: 0.1.2
 */
GOrmQuery*
g_orm_query_subquery (GOrmQuery   *query,
                      const gchar *property_name,
                      const gchar *operator,
                      GOrmQuery   *subquery)
{
  gchar **subquery_strv;
  gchar *subquery_sql_string;
  gchar *full_subquery_clause;

  GHashTableIter iter;
  gpointer key, value;

  g_return_val_if_fail (G_IS_OBJECT (query), NULL);
  g_return_val_if_fail (property_name != NULL, query);
  g_return_val_if_fail (operator != NULL, query);
  g_return_val_if_fail (G_IS_OBJECT (subquery), query);

  /* 1. Trata o operador lógico implícito na query principal (AND padrão) */
  if (query->len != 0) {
    g_strv_builder_add (query->sql, G_ORM_OPERATOR_AND);
    query->len += 1;
  }

  /* 2. Recupera a string SQL bruta gerada pela subquery */
  /* Nota: Ajuste o método de recuperação abaixo conforme a estrutura do seu ORM (ex: g_strv_builder_end ou uma propriedade text) */
  subquery_strv = g_strv_builder_end (subquery->sql);
  subquery_sql_string = g_strjoinv (" ", subquery_strv);
  g_strfreev (subquery_strv);

  /* 3. Monta a cláusula envolvendo a subquery entre parênteses */
  full_subquery_clause = g_strdup_printf ("(%s)", subquery_sql_string);
  g_free (subquery_sql_string);

  /* 4. Adiciona a estrutura [prop] [IN] [(subquery)] na query principal */
  g_strv_builder_add (query->sql, property_name);
  g_strv_builder_add (query->sql, operator);
  g_strv_builder_add (query->sql, full_subquery_clause);
  g_free (full_subquery_clause);

  query->len += 3;

  /* 5. Mescla a HashTable de valores da subquery para a query principal */
  g_hash_table_iter_init (&iter, subquery->values);

  while (g_hash_table_iter_next (&iter, &key, &value)) {
    GValue *sub_val = (GValue *)value;
    GValue *value_copy = g_new0 (GValue, 1);

    g_value_init (value_copy, G_VALUE_TYPE (sub_val));
    g_value_copy (sub_val, value_copy);

    /* Insere na tabela principal copiando a chave de forma segura */
    g_hash_table_insert (query->values, g_strdup ((const gchar *)key), value_copy);
  }

  /* 6. Libera a subquery que já foi totalmente absorvida */
  // g_object_unref (subquery);

  return query;
}

gchar *
g_orm_query_to_string (GOrmQuery *query)
{
  gchar **tokens;
  gchar *sql_string = NULL;
  gchar *temp = NULL;

  g_return_val_if_fail (G_IS_OBJECT (query), NULL);
  g_return_val_if_fail (query->sql != NULL, NULL);

  tokens = g_strv_builder_end (query->sql);

  if (tokens == NULL || !g_orm_query_is_where (query)) {
    sql_string = g_strdup ("");
  } else {
    sql_string = g_strjoinv (" ", tokens);
    g_strv_builder_addv (query->sql, (const gchar **) tokens);
  }
  g_strfreev (tokens);

  /* CORREÇÃO: Vazamentos encadeados por g_strconcat e g_strdup_printf resolvidos */
  if (query->between && g_strcmp0 (query->between, "") != 0) {
    temp = sql_string;
    sql_string = g_strconcat (temp, " ", query->between, NULL);
    g_free (temp);
  }

  if (query->order_by && g_strcmp0 (query->order_by, "") != 0) {
    gchar *order_str = NULL;
    order_str = g_strdup_printf (" ORDER BY %s", query->order_by);
    temp = sql_string;
    sql_string = g_strconcat (temp, order_str, NULL);
    g_free (temp);
    g_free (order_str);
  }

  if (query->limit > 0) {
    gchar *limit_str = NULL;
    if (query->page > 0) {
      guint regs_offset = (((guint) query->page) - 1) * query->limit;
      limit_str = g_strdup_printf (" LIMIT %u OFFSET %u", (guint) query->limit, regs_offset);
      // TODO generic QUERY - MySQL, PostgreSQL, SQL Server, Oracle, add Variable Provider...
    } else {
      limit_str = g_strdup_printf (" LIMIT %u", (guint) query->limit);
    }
    temp = sql_string;
    sql_string = g_strconcat (temp, limit_str, NULL);
    g_free (temp);
    g_free (limit_str);
  }

  return sql_string;
}

guint64
g_orm_query_get_limit (GOrmQuery *query)
{
  g_return_val_if_fail (G_IS_OBJECT (query), 0);
  return query->limit;
}

void
g_orm_query_set_limit (GOrmQuery *query, guint64 limit)
{
  g_return_if_fail (G_IS_OBJECT (query));
  query->limit = limit;
}


guint64
g_orm_query_get_page (GOrmQuery *query)
{
  g_return_val_if_fail (G_IS_OBJECT (query), 0);
  return query->page;
}

void
g_orm_query_set_page (GOrmQuery *query, guint64 page)
{
  g_return_if_fail (G_IS_OBJECT (query));
  query->page = page;
}

const gchar *
g_orm_query_get_order_by (GOrmQuery *query)
{
  g_return_val_if_fail (G_IS_OBJECT (query), NULL);
  return query->order_by;
}

void
g_orm_query_set_order_by (GOrmQuery *query, const gchar *order_by)
{
  g_return_if_fail (G_IS_OBJECT (query));

  // 1. Evita processamento redundante se o valor for idêntico
  if (g_strcmp0 (query->order_by, order_by) == 0)
    return;

  // 2. Libera a string antiga alocada anteriormente
  g_free (query->order_by);

  // 3. Duplica e armazena de forma segura a nova string (ou aceita NULL)
  query->order_by = g_strdup (order_by);
}

const gchar *
g_orm_query_get_between (GOrmQuery *query)
{
  g_return_val_if_fail (G_IS_OBJECT (query), NULL);
  return query->between;
}

void
g_orm_query_set_between (GOrmQuery *query, const gchar *between)
{
  g_return_if_fail (G_IS_OBJECT (query));

  // 1. Evita processamento redundante se o valor for idêntico
  if (g_strcmp0 (query->between, between) == 0)
    return;

  // 2. Libera a string antiga alocada anteriormente
  g_free (query->between);

  // 3. Duplica e armazena de forma segura a nova string (ou aceita NULL)
  query->between = g_strdup (between);
}

static void
_ler_item (gpointer chave, gpointer valor, gpointer user_data) {
  gchar *chave_str = (gchar *)chave;
  GValue *gval = (GValue *)valor;
  GError *error = NULL;

  GdaSet *params = user_data;

  GdaHolder *holder = gda_set_get_holder (params, chave_str);
  if (holder) {
    gda_holder_set_value (holder, gval, &error);
    if (error){
      g_warning ("ERROR: %s", error->message);
      g_error_free (error);// TODO change
    }
  }else{
    g_print ("AVISO: Campo não encontrado %s\n", chave_str);
  }
}

void
g_orm_query_set_params_populate (GOrmQuery *query, GdaSet *params){
  // g_return_if_fail (params != NULL);

  if (!params)
    return;

  g_hash_table_foreach(query->values, _ler_item, (gpointer)params);
}

gboolean
g_orm_query_is_where (GOrmQuery *query){
  g_return_val_if_fail (query!=NULL, FALSE);
  if (query->len == 0 && query->between == NULL)
    return FALSE;
  if (query->len == 0)
    return FALSE;
  return TRUE;
}
