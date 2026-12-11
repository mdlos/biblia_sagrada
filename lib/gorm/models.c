/* models.c
 *
 * Copyright 2024 Teofanes Paz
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

#define G_LOG_DOMAIN "G_ORM_MODELS"

#include "config.h"
#include "models.h"
#include "database.h"
#include "context.h"
#include "meta.h"

#include <glib.h>

#include <libgda/libgda.h>

struct _GOrmModelsPrivate
{
  GOrmMeta *_meta;
  guint uuid;
};

G_DEFINE_TYPE_WITH_CODE (GOrmModels, g_orm_models, G_TYPE_OBJECT,
                         G_ADD_PRIVATE (GOrmModels))
//G_DEFINE_TYPE_WITH_PRIVATE (GOrmModels, g_orm_models, G_TYPE_OBJECT)
  //,G_ADD_PRIVATE (GOrmModels) )

enum
{
  PROP_NONE,
  PROP_MODELS_PK,
  PROP_MODELS_TABLE_NAME,
  PROP_MODELS_ORDER_BY,
};

static gchar*
_g_param_spec_get_name_fixme_db (GParamSpec *pspec);

static gboolean
_g_orm_is_integer_type (GType type);

static gchar *
g_orm_models_build_columns_sql (GOrmModels *models, const gchar* provider);

static void
g_orm_models_populate_parameters (GOrmModels *self, GdaSet *params, GParamSpec **properties, guint n_properties, gboolean ignore_pk);

static void
g_orm_models_get_property  (GObject    *object,
                            guint       prop_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  GOrmModels *models = G_ORM_MODELS (object);
  switch (prop_id)
    {
    case PROP_MODELS_PK:
      g_value_set_string (value,
                          g_orm_models_get_pk (models));
      break;
    case PROP_MODELS_TABLE_NAME:
      g_value_set_string (value,
                          g_orm_models_get_table_name (models));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}
static void
g_orm_models_set_property  (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  GOrmModels *models = G_ORM_MODELS (object);
  switch (prop_id)
    {
    case PROP_MODELS_PK:
      g_orm_models_set_pk (models, g_value_get_string (value));
      break;
    case PROP_MODELS_TABLE_NAME:
      g_orm_models_set_table_name (models, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static GString*
g_orm_models_insert_get_sql (GOrmModels *self, GType pk_type, const gchar *pk_field, GParamSpec **properties, guint n_properties, gboolean force_pk)
{
  GString *sql = g_string_new ("");
  GString *fields = g_string_new ("");
  GString *values = g_string_new ("");
  gboolean first = TRUE;

  for (guint i = 0; i < n_properties; i++) {
    GParamSpec *pspec = properties[i];
    g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);
    const gchar *null_mod = g_str_has_suffix (prop_name, "_id") ? "::null" : "";

    if (g_strcmp0 (prop_name, "table_name") == 0 || g_strcmp0 (prop_name, "model_pk") == 0 || (!force_pk && g_strcmp0 (prop_name, g_orm_models_get_pk (self)) == 0))
      continue;

    if (!(pspec->flags & G_PARAM_WRITABLE))
      continue;

    if (!first) {
      g_string_append (fields, ", ");
      g_string_append (values, ", ");
    }

    if (g_strcmp0 (prop_name, "text") != 0 && g_strcmp0 (prop_name, "bool") != 0)
      g_string_append_printf (fields, "\"%s\"", prop_name);
    else
      g_string_append (fields, prop_name);

    if (g_type_is_a (pspec->value_type, G_TYPE_STRING))
      g_string_append_printf (values, "##%s::string", prop_name);
    else if (_g_orm_is_integer_type (pspec->value_type))
      g_string_append_printf (values, "##%s::int%s", prop_name, null_mod);
    else if (g_type_is_a (pspec->value_type, G_TYPE_BOOLEAN))
      g_string_append_printf (values, "##%s::int", prop_name);
    else
      g_string_append_printf (values, "##%s", prop_name);

    first = FALSE;
  }

  g_string_append_printf (sql, "INSERT INTO %s (%s) VALUES (%s)", g_orm_models_get_table_name (self), fields->str, values->str);
  g_string_free (fields, TRUE);
  g_string_free (values, TRUE);

  return sql;
}
static GString*
g_orm_models_update_get_sql (GOrmModels *self, GType pk_type, const gchar *pk_field, GParamSpec **properties, guint n_properties)
{
  GString *sql = g_string_new ("");
  gboolean first = TRUE;

  g_string_append_printf (sql, "UPDATE %s SET ", g_orm_models_get_table_name (self));

  for (guint i = 0; i < n_properties; i++) {
    GParamSpec *pspec = properties[i];
    g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);
    const gchar *null_mod = g_str_has_suffix (prop_name, "_id") ? "::null" : "";

    if (g_strcmp0 (prop_name, "table_name") == 0 || g_strcmp0 (prop_name, "model_pk") == 0 || g_strcmp0 (prop_name, pk_field) == 0)
      continue;

    if (!(pspec->flags & G_PARAM_WRITABLE))
      continue;

    if (!first)
      g_string_append (sql, ", ");

    if (g_strcmp0 (prop_name, "text") != 0 && g_strcmp0 (prop_name, "bool") != 0)
      g_string_append_printf (sql, "\"%s\"", prop_name);
    else
      g_string_append (sql, prop_name);

    if (g_type_is_a (pspec->value_type, G_TYPE_STRING))
      g_string_append_printf (sql, " = ##%s::string", prop_name);
    else if (_g_orm_is_integer_type (pspec->value_type))
      g_string_append_printf (sql, " = ##%s::int%s", prop_name, null_mod);
    else if (g_type_is_a (pspec->value_type, G_TYPE_BOOLEAN))
      g_string_append_printf (sql, " = ##%s::int", prop_name);
    else
      g_string_append_printf (sql, " = ##%s", prop_name);

    first = FALSE;
  }

  if (_g_orm_is_integer_type (pk_type))
    g_string_append_printf (sql, " WHERE %s = ##%s::int", pk_field, pk_field);
  else
    g_string_append_printf (sql, " WHERE %s = ##%s::string", pk_field, pk_field);

  return sql;
}

static void
g_orm_models_real_save (GOrmModels *self, GOrmContext *context)
{
  //GOrmModelsPrivate *priv;
  const gchar *pk_field;
  GType pk_type;
  gboolean is_update = FALSE;

  GOrmDatabase *database = NULL;
  GdaConnection *conn;
  GError *error = NULL;

  GdaSqlParser *parser;
  GdaStatement *stmt;
  GdaSet *params = NULL;

  GObjectClass *obj_class;
  GParamSpec **properties;
  guint n_properties;

  GString *sql;
  gint rows_affected;

  gboolean opennig = FALSE;

  g_return_if_fail (G_ORM_IS_MODELS (self));
  g_return_if_fail (context != NULL);

  //priv = g_orm_models_get_instance_private (self);
  pk_field = g_orm_models_get_pk (self);// priv->pk ? priv->pk : "id";
  pk_type = g_orm_models_get_pk_type (self);

  // Verifica se o objeto já possui uma PK válida para determinar se é UPDATE
  if (g_type_is_a (pk_type, G_TYPE_INT) || g_type_is_a (pk_type, G_TYPE_UINT) ||
      g_type_is_a (pk_type, G_TYPE_INT64) || g_type_is_a (pk_type, G_TYPE_LONG))
    {
      guint64 id_val = 0;
      g_object_get (self, pk_field, &id_val, NULL);
      if (id_val > 0)
        is_update = TRUE;
    }
  else if (g_type_is_a (pk_type, G_TYPE_STRING))
    {
      gchar *str_id = NULL;
      g_object_get (self, pk_field, &str_id, NULL);
      if (str_id && *str_id != '\0')
        is_update = TRUE;
      g_free (str_id);
    }

  // Recupera a conexão do banco
  conn = g_orm_context_get_conn (context);
  if (!conn){
    database = g_orm_context_get_database (context);
    conn = g_orm_database_connection_open (database, &error);
    if (error){
      g_message ("ERROR OPENING CONNECTION: %s", error->message);
      g_clear_error (&error);
      return;
    }
    opennig = TRUE;
  }

  // Construção dinâmica do SQL (Insert ou Update)
  obj_class = G_OBJECT_GET_CLASS (self);

  properties = g_object_class_list_properties (obj_class, &n_properties);

  if (is_update){
    sql = g_orm_models_update_get_sql (self, pk_type, pk_field, properties, n_properties);
  } else {
    sql = g_orm_models_insert_get_sql (self, pk_type, pk_field, properties, n_properties, FALSE);
  }

#ifdef DEBUG
  g_message ("SQL SAVE (%s): %s\n", is_update ? "UPDATE" : "INSERT", sql->str);
#endif

  parser = gda_connection_create_parser (conn);
  stmt = gda_sql_parser_parse_string (parser, sql->str, NULL, &error);
  g_object_unref (parser);

  if (error)
    {
      g_message ("ERROR PARSING SAVE SQL: %s", error->message);
      g_clear_error (&error);
      g_free (properties);
      g_string_free (sql, TRUE);
      if (opennig)
        gda_connection_close (conn, NULL);
      return;
    }

  // --- CORREÇÃO AQUI: Deixamos o Statement criar e tipar a lista de parâmetros automaticamente ---
  gda_statement_get_parameters (stmt, &params, &error);
  if (error)
    {
      g_warning ("Declare ERROR Params: %s", error->message);
      g_clear_error (&error);
    }

  // Agora apenas populamos os valores dentro dos Holders já gerados e validados pelo Libgda
  if (params){
    g_orm_models_populate_parameters (self, params, properties, n_properties, FALSE);
  }

  // Executa o Statement passando o GdaSet de parâmetros tipado corretamente
  rows_affected = gda_connection_statement_execute_non_select (conn, stmt, params, NULL, &error);
  g_object_unref (stmt);
  if (params)
    g_object_unref (params);

  if (error){
    g_warning ("ERROR EXECUTING SAVE (%s) STATEMENT: %s", is_update ? "UPDATE" : "INSERT", error->message);
    g_clear_error (&error);
    g_free (properties);
    g_string_free (sql, TRUE);
    if (opennig)
      gda_connection_close (conn, NULL);
    return;
  }

  if ( (rows_affected==0) && is_update ){
    params = NULL;
    g_string_free (sql, TRUE);
    sql = g_orm_models_insert_get_sql (self, pk_type, pk_field, properties, n_properties, TRUE);
    parser = gda_connection_create_parser (conn);
    stmt = gda_sql_parser_parse_string (parser, sql->str, NULL, &error);
    g_object_unref (parser);
    if (error){
      g_message ("ERROR PARSING SAVE SQL 2: %s", error->message);
      g_clear_error (&error);
      g_free (properties);
      g_string_free (sql, TRUE);
      if (opennig)
        gda_connection_close (conn, NULL);
      return;
    }
    gda_statement_get_parameters (stmt, &params, &error);
    if (error){
      g_clear_error (&error);
    }
    if (params){
      g_orm_models_populate_parameters (self, params, properties, n_properties, FALSE);
    }

    // Executa o Statement passando o GdaSet de parâmetros tipado corretamente
    rows_affected = gda_connection_statement_execute_non_select (conn, stmt, params, NULL, &error);
    g_object_unref (stmt);
    if (params)
      g_object_unref (params);
  }

  g_free (properties);

  if (rows_affected < 0 && error){
    g_warning ("ERROR EXECUTING SAVE STATEMENT: %s", error->message);
    g_clear_error (&error);
    g_message ("SQL: %s", sql->str);
    g_string_free (sql, TRUE);
    if (opennig)
      gda_connection_close (conn, NULL);
    return;
  }
  g_string_free (sql, TRUE);
#ifdef DEBUG
  g_message ("Objeto salvo com sucesso (FIRST ACTION %s). Linhas afetadas: %d", is_update ? "UPDATE" : "INSERT", rows_affected);
#endif

  if (opennig)
    gda_connection_close (conn, NULL);
}

static void
g_orm_models_real_read (GOrmModels *self, GOrmContext *context)
{
  //GOrmModelsPrivate *priv;
  const gchar *pk_field;
  GType pk_type;

  GOrmDatabase *database;
  GdaConnection *conn;
  GdaSqlParser *parser;
  gchar *sql; // Removido const para permitir g_free
  GdaStatement *stmt;
  GdaSet *params = NULL;
  GdaDataModel *model;
  GError *error = NULL;
  gboolean opennig = FALSE;

  g_return_if_fail (G_ORM_IS_MODELS (self));

  //priv = g_orm_models_get_instance_private (self);
  pk_field = g_orm_models_get_pk (self);//priv->pk ? priv->pk : "id";

  conn = g_orm_context_get_conn (context);
  if (!conn){
    database = g_orm_context_get_database (context);
    conn = g_orm_database_connection_open (database, &error);
    if (error){
      g_message ("ERROR OPENING CONNECTION: %s", error->message);
      g_clear_error (&error);
      return;
    }
    opennig = TRUE;
  }

  parser = gda_connection_create_parser (conn);

  pk_type = g_orm_models_get_pk_type (self);
  /* Correção do parser do Libgda: criamos o parâmetro sem a coerção na string SQL */
  if (g_type_is_a (pk_type, G_TYPE_INT) || g_type_is_a (pk_type, G_TYPE_UINT) ||
          g_type_is_a (pk_type, G_TYPE_INT64) || g_type_is_a (pk_type, G_TYPE_LONG))
    sql = g_strdup_printf ("SELECT * FROM %s WHERE %s = ##%s::int", g_orm_models_get_table_name(self), pk_field, pk_field);
  else
    sql = g_strdup_printf ("SELECT * FROM %s WHERE %s = ##%s::string", g_orm_models_get_table_name(self), pk_field, pk_field);
#ifdef DEBUG
  g_message ("%s\n", sql);
#endif
  stmt = gda_sql_parser_parse_string (parser, sql, NULL, &error);
  g_object_unref (parser);
  g_free (sql); // Evita Memory Leak

  if (error){
    g_message ("ERROR PARSING: %s", error->message);
    g_clear_error (&error);// TODO return ERROR
    if (opennig) gda_connection_close (conn, NULL);
    return;
  }

  gda_statement_get_parameters (stmt, &params, &error);
  if (error) {
    g_clear_error (&error);
  }

  /*
  gda_statement_get_parameters (stmt, &params, &error);
  if (error){
    g_message ("ERROR PARAMETERS: %s", error->message);
    g_object_unref (stmt);
    return;
  }
  */
  //params = gda_set_new_inline (0, pk_field, pk_type, NULL);

  /* Configuração segura do parâmetro ID baseado no tipo real da PK */
  if (params) {
    GdaHolder *holder = gda_set_get_holder (params, pk_field);
    if (holder) {
      GValue gval = G_VALUE_INIT;
      g_value_init (&gval, pk_type);

      // Extrai o valor do ID do seu próprio objeto ORM
      if (g_type_is_a (pk_type, G_TYPE_INT) || g_type_is_a (pk_type, G_TYPE_UINT) ||
          g_type_is_a (pk_type, G_TYPE_INT64) || g_type_is_a (pk_type, G_TYPE_LONG))
      {
        guint id = 0; // TODO corrigir o possivel vazamento de memoria por tamanho incopativel, se for 64, e tentar salvar em menor
        g_object_get (self, pk_field, &id, NULL);
        g_value_set_uint (&gval, id); // Define como inteiro/numérico
      } else {
        gchar *str_id = NULL;
        g_object_get (self, pk_field, &str_id, NULL);
#ifdef DEBUG
        g_print ("Variable PK: %s, Value: %s\n", pk_field, str_id);
#endif
        g_value_take_string (&gval, str_id); // Define como string (ex: UUID)
      }

      gda_holder_set_value (holder, &gval, &error);
      g_value_unset (&gval);

      if (error) {
        g_message ("ERROR SETTING VALUE: %s", error->message);
        g_clear_error (&error);
        g_object_unref (params);
        g_object_unref (stmt);
        if (opennig) gda_connection_close (conn, NULL);
        return;
      }
    }
  }

  model = gda_connection_statement_execute_select (conn, stmt, params, &error);
  if (error){
    g_message ("ERROR SELECT READ: %s", error->message);
    g_clear_error (&error);
    if (params) g_object_unref (params);
    g_object_unref (stmt);
    if (opennig) gda_connection_close (conn, NULL);
    return;
  }

  g_orm_models_populate_with_data (self, 0, model, &error);

  if (error) {
    g_message ("POPULATE: %s", error->message);
    g_clear_error (&error);
  }

  // Limpeza correta de recursos
  if (model) g_object_unref (model);
  if (params) g_object_unref (params);
  g_object_unref (stmt);

  if (opennig)
    gda_connection_close (conn, &error);
}


static void
g_orm_models_real_delete (GOrmModels *self, GOrmContext *context)
{
  const gchar *pk_field;
  GType pk_type;

  GOrmDatabase *database;
  GdaConnection *conn;
  GdaSqlParser *parser;
  gchar *sql; // Removido const para permitir g_free
  GdaStatement *stmt;
  GdaSet *params = NULL;
  GError *error = NULL;
  gboolean opennig = FALSE;

  gint rows_affected;

  g_return_if_fail (G_ORM_IS_MODELS (self));

  //priv = g_orm_models_get_instance_private (self);
  pk_field = g_orm_models_get_pk (self);//priv->pk ? priv->pk : "id";

  conn = g_orm_context_get_conn (context);
  if (!conn){
    database = g_orm_context_get_database (context);
    conn = g_orm_database_connection_open (database, &error);
    if (error){
      g_message ("ERROR OPENING CONNECTION: %s", error->message);
      g_clear_error (&error);
      return;
    }
    opennig = TRUE;
  }

  parser = gda_connection_create_parser (conn);

  pk_type = g_orm_models_get_pk_type (self);
  /* Correção do parser do Libgda: criamos o parâmetro sem a coerção na string SQL */
  if (g_type_is_a (pk_type, G_TYPE_INT) || g_type_is_a (pk_type, G_TYPE_UINT) ||
          g_type_is_a (pk_type, G_TYPE_INT64) || g_type_is_a (pk_type, G_TYPE_LONG))
    sql = g_strdup_printf ("DELETE FROM %s WHERE %s = ##%s::int", g_orm_models_get_table_name(self), pk_field, pk_field);
  else
    sql = g_strdup_printf ("DELETE FROM %s WHERE %s = ##%s::string", g_orm_models_get_table_name(self), pk_field, pk_field);
#ifdef DEBUG
  g_message ("%s\n", sql);
#endif
  stmt = gda_sql_parser_parse_string (parser, sql, NULL, &error);
  g_object_unref (parser);
  g_free (sql); // Evita Memory Leak

  if (error){
    g_message ("ERROR PARSING: %s", error->message);
    g_clear_error (&error);// TODO return ERROR
    if (opennig) gda_connection_close (conn, NULL);
    return;
  }

  gda_statement_get_parameters (stmt, &params, &error);
  if (error) {
    g_clear_error (&error);
  }

  /* Configuração segura do parâmetro ID baseado no tipo real da PK */
  if (params) {
    GdaHolder *holder = gda_set_get_holder (params, pk_field);
    if (holder) {
      GValue gval = G_VALUE_INIT;
      g_value_init (&gval, pk_type);

      // Extrai o valor do ID do seu próprio objeto ORM
      if (g_type_is_a (pk_type, G_TYPE_INT) || g_type_is_a (pk_type, G_TYPE_UINT) ||
          g_type_is_a (pk_type, G_TYPE_INT64) || g_type_is_a (pk_type, G_TYPE_LONG))
      {
        guint id = 0; // TODO corrigir o possivel vazamento de memoria por tamanho incopativel, se for 64, e tentar salvar em menor
        g_object_get (self, pk_field, &id, NULL);
        g_value_set_uint (&gval, id); // Define como inteiro/numérico
      } else {
        gchar *str_id = NULL;
        g_object_get (self, pk_field, &str_id, NULL);
        // g_print ("Variable PK: %s, Value: %s\n", pk_field, str_id);
        g_value_take_string (&gval, str_id); // Define como string (ex: UUID)
      }

      gda_holder_set_value (holder, &gval, &error);
      g_value_unset (&gval);

      if (error) {
        g_message ("ERROR SETTING VALUE: %s", error->message);
        g_clear_error (&error);
        g_object_unref (params);
        g_object_unref (stmt);
        if (opennig) gda_connection_close (conn, NULL);
        return;
      }
    }
  }

  // Executa o Statement passando o GdaSet de parâmetros tipado corretamente
  rows_affected = gda_connection_statement_execute_non_select (conn, stmt, params, NULL, &error);
  g_object_unref (stmt);
  if (params)
    g_object_unref (params);

  if (error || rows_affected < 1){
    g_message ("Nenhuma alteração feita no DELETE: %s", error ? error->message : "Sem Error" );
    g_clear_error (&error);
  }

  if (opennig) gda_connection_close (conn, NULL);
}

static void
g_orm_models_real_order (GOrmModels       *models,
                         const gchar      *order_by)
{
  g_print ("ORDER\n");
}

static void
g_orm_models_real_create (GOrmModels *models, GOrmContext *context)
{
  // GOrmModelsPrivate *priv;
  GdaConnection *cnc;
  GError *error = NULL;
  gchar *columns_sql;
  gchar *sql;
  gboolean status;
  const gchar *pk_field;

  gboolean opennig = FALSE;

  g_return_if_fail (G_ORM_IS_MODELS (models));
  g_return_if_fail (context!=NULL);

  //priv = g_orm_models_get_instance_private (models);

  // Segurança: Garante que o nome da tabela foi definido antes de rodar o SQL
  //if (priv->table_name == NULL || *priv->table_name == '\0')
  //{
  //  g_warning ("Não é possível criar a tabela: 'table-name' está vazio.");
  //  return;
  //}

  /*
   * 1. Obter a conexão ativa da Libgda.
   * Aqui assumimos que você possui uma conexão global ou uma propriedade que a passe.
   * Exemplo fictício puxando de uma variável ou singleton seu:
   */
  cnc = g_orm_context_get_conn (context);
  if (!cnc){
    cnc = g_orm_database_connection_open (g_orm_context_get_database (context), &error);
    if (error){
      g_message ("ERROR OPENING CONNECTION: %s", error->message);
      g_clear_error (&error);
      return;
    }
    if (cnc == NULL || !gda_connection_is_opened (cnc))
    {
      g_warning ("Falha ao executar CREATE TABLE: Sem conexão ativa com o banco.");
      return;
    }
    opennig = TRUE;
  }

  // Define qual campo será a Chave Primária (PK). Se nulo, assume "id"
  pk_field = g_orm_models_get_pk (models);//priv->pk ? priv->pk : "id";

  // Gera a lista dinâmica de colunas baseado nas propriedades instaladas
  columns_sql = g_orm_models_build_columns_sql (models, gda_connection_get_provider_name (cnc) );

  // Monta o comando SQL completo combinando a PK e as colunas dinâmicas
  if (columns_sql && *columns_sql != '\0')
    {
      sql = g_strdup_printf ("CREATE TABLE IF NOT EXISTS %s ("
                             "%s"
                             ");",
                             g_orm_models_get_table_name(models), columns_sql);
    }
  else
    {
      // Caso o objeto não tenha nenhuma propriedade extra instalada além da PK
      sql = g_strdup_printf ("CREATE TABLE IF NOT EXISTS %s (%s TEXT PRIMARY KEY);",
                             g_orm_models_get_table_name(models), pk_field);
    }

  g_free (columns_sql);

  /* 3. Executar o comando SQL diretamente no banco conectado */
  status = gda_connection_execute_non_select_command (cnc, sql, &error);

#ifdef DEBUG
  g_print ("SQL CREATE TABLE: %s\n", sql);
#endif

  if (!status && (error!=NULL))
    {
      g_critical ("Erro ao criar tabela '%s': %s",
                  g_orm_models_get_table_name(models),
                  error ? error->message : "Erro desconhecido");
      g_clear_error (&error);
    }
  else
    {
      g_message ("Tabela '%s' verificada/criada com sucesso via Libgda.", g_orm_models_get_table_name(models));
    }

  // 4. Liberar a string SQL gerada dinamicamente
  g_free (sql);

  if (opennig)
    gda_connection_close (cnc, NULL);
}

static void
g_orm_models_finalize (GObject *object)
{
  //GOrmModels *self = G_ORM_MODELS (object);
  //GOrmModelsPrivate *priv = g_orm_models_get_instance_private (self);

  //if (priv->_meta) {
  //  g_clear_object (&priv->_meta);
  //}

  //g_free (priv->pk);
  //g_free (priv->table_name);
  //g_free (priv->order_by);

  // Se suas listas armazenam dados dinâmicos, libere os dados antes (ex: g_list_free_full)
  //g_list_free (priv->uniques);
  //g_list_free (priv->fk);

  // Encadeia a chamada para o finalize do GObject pai
  G_OBJECT_CLASS (g_orm_models_parent_class)->finalize (object);
}

static void
g_orm_models_init (GOrmModels *self)
{
  //self->priv = g_orm_models_get_instance_private (self);

//#define G_ORM_META_DEFAULT_TABLE_NAME(x) g_type_name(G_OBJECT_TYPE(x))

  //  g_message ("TIPO: %s", G_ORM_META_DEFAULT_TABLE_NAME(self));
}

static void
g_orm_models_class_init (GOrmModelsClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  object_class->finalize = g_orm_models_finalize;
  object_class->get_property = g_orm_models_get_property;
  object_class->set_property = g_orm_models_set_property;

  class->save = g_orm_models_real_save;
  class->read = g_orm_models_real_read;
  class->del  = g_orm_models_real_delete;

  class->order = g_orm_models_real_order;
  class->create = g_orm_models_real_create;

  /**
   * GOrmModels:model-pk:
   *
   * The unique identifier for the model.
   */
  g_object_class_install_property (object_class, PROP_MODELS_PK,
    g_param_spec_string ("model-pk", NULL, NULL,
                         NULL, G_PARAM_READWRITE |
                         G_PARAM_STATIC_STRINGS));
  /**
   * GOrmModels:table-name:
   *
   * The unique identifier for the model.
   */
  g_object_class_install_property (object_class, PROP_MODELS_TABLE_NAME,
    g_param_spec_string ("table-name", NULL, NULL,
                         NULL, G_PARAM_READWRITE |
                         G_PARAM_STATIC_STRINGS));

}


/**
 * g_orm_models_get_pk:
 * @model: a #GOrmModels
 *
 * Gets the unique identifier for @model.
 *
 * Returns: (nullable): the identifier for @model, owned by @model
 **/
const gchar *
g_orm_models_get_pk (GOrmModels *model)
{
  GOrmModelsPrivate *priv;
  g_return_val_if_fail (G_ORM_IS_MODELS (model), NULL);

  priv = ((GOrmModelsPrivate*)g_orm_models_get_instance_private (model) );

  if (!priv->_meta)
    priv->_meta = g_orm_models_get_meta ( G_OBJECT_TYPE (model) );

  return g_orm_meta_get_primary_key (priv->_meta);
}

/**
 * g_orm_models_set_pk:
 * @model: a #GOrmModels
 * @pk: (nullable): the identifier for @model
 *
 * Sets the unique identifier for @model.
 *
 * The model id can only be modified if @model has not yet
 * been registered.
 *
 * If non-%NULL, the model id must be valid.  See
 * g_orm_models_pk_is_valid().
 **/
void
g_orm_models_set_pk (GOrmModels *model, const gchar *pk)
{
  GOrmModelsPrivate *priv;
  g_return_if_fail (G_ORM_IS_MODELS (model));

  priv = ((GOrmModelsPrivate*)g_orm_models_get_instance_private (model) );

  if (!priv->_meta)
    priv->_meta = g_orm_models_get_meta ( G_OBJECT_TYPE (model) );

  if (g_strcmp0 (g_orm_meta_get_primary_key (priv->_meta), pk) != 0){
    g_orm_meta_set_primary_key (priv->_meta, g_strdup (pk));
    g_object_notify (G_OBJECT (model), "model-pk");
  }
}

GType
g_orm_models_get_pk_type (GOrmModels *model)
{
  //GOrmModelsPrivate* priv = g_orm_models_get_instance_private (model);
  GObjectClass *obj_class = G_OBJECT_GET_CLASS (model);
  GParamSpec **properties;
  guint n_properties;
  const gchar *pk_field = g_orm_models_get_pk (model);//priv->pk ? priv->pk : "id";

  properties = g_object_class_list_properties (obj_class, &n_properties);

  for (guint i = 0; i < n_properties; i++)
  {
    GType prop_type;
    GParamSpec *pspec = properties[i];
    g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);
    prop_type = pspec->value_type;

    if (g_strcmp0 (prop_name, pk_field) == 0){
      g_free (properties);
      return prop_type;
    }
  }
  g_free (properties);
  return G_TYPE_NONE;
}


const gchar *
g_orm_models_get_table_name (GOrmModels *model)
{
  GOrmModelsPrivate *priv;
  g_return_val_if_fail (G_ORM_IS_MODELS (model), NULL);

  priv = ((GOrmModelsPrivate*)g_orm_models_get_instance_private (model) );

  if (!priv->_meta)
    priv->_meta = g_orm_models_get_meta ( G_OBJECT_TYPE (model) );

  return g_orm_meta_get_table_name (priv->_meta);
}

void
g_orm_models_set_table_name (GOrmModels *model, const gchar *table_name)
{
  GOrmModelsPrivate *priv;
  g_return_if_fail (G_ORM_IS_MODELS (model));

  priv = ((GOrmModelsPrivate*)g_orm_models_get_instance_private (model) );

  if (!priv->_meta)
    priv->_meta = g_orm_models_get_meta ( G_OBJECT_TYPE (model) );

  if (g_strcmp0 (g_orm_meta_get_table_name (priv->_meta), table_name) != 0){
    g_orm_meta_set_table_name (priv->_meta, g_strdup (table_name));
    g_object_notify (G_OBJECT (model), "table-name");
  }
}

void
g_orm_models_save (GOrmModels *models, GOrmContext *context)
{
  GOrmModelsClass *class;
  g_return_if_fail (G_ORM_IS_MODELS (models));

  class = G_ORM_MODELS_GET_CLASS (models);
  class->save (models, context);
}

void
g_orm_models_read (GOrmModels *models, GOrmContext *context)
{
  GOrmModelsClass *class;
  g_return_if_fail (G_ORM_IS_MODELS (models));
  g_return_if_fail (context!=NULL);

  class = G_ORM_MODELS_GET_CLASS (models);
  class->read (models, context);
}

void
g_orm_models_delete (GOrmModels *models, GOrmContext *context)
{
  GOrmModelsClass *class;
  g_return_if_fail (G_ORM_IS_MODELS (models));

  class = G_ORM_MODELS_GET_CLASS (models);
  class->del (models, context);
}

void
g_orm_models_create (GOrmModels *models, GOrmContext *context)
{
  GOrmModelsClass *class;
  g_return_if_fail (G_ORM_IS_MODELS (models));

  class = G_ORM_MODELS_GET_CLASS (models);
  class->create (models, context);
}

static gchar *
g_orm_models_build_columns_sql (GOrmModels *models, const gchar* provider)
{
  GObjectClass *obj_class = G_OBJECT_GET_CLASS (models);
  GParamSpec **properties;
  guint n_properties;
  GString *columns_sql;
  // gchar *result;

  // Lista todas as propriedades instaladas nesta classe/objeto
  properties = g_object_class_list_properties (obj_class, &n_properties);
  columns_sql = g_string_new ("");

  for (guint i = 0; i < n_properties; i++)
    {
      GParamSpec *pspec = properties[i];
      g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);
      GType prop_type = pspec->value_type;
      const gchar *sql_type = NULL;

      // Ignora propriedades de controle da ORM que não vão para o Banco de Dados
      if (g_strcmp0 (prop_name, "table_name") == 0 || g_strcmp0 (prop_name, "model_pk") == 0)
        continue;

      // Mapeamento automático de tipos GObject -> SQL
      if (g_type_is_a (prop_type, G_TYPE_STRING))
        {
          sql_type = "TEXT";
        }
      else if (g_type_is_a (prop_type, G_TYPE_INT) || g_type_is_a (prop_type, G_TYPE_UINT) || g_type_is_a (prop_type, G_TYPE_INT64) || g_type_is_a (prop_type, G_TYPE_LONG))
        {
          sql_type = "INTEGER";
          if (g_strcmp0 (prop_name, g_orm_models_get_pk (models)) == 0){
            if (g_strcmp0 (provider, "PostgreSQL") == 0)
            {
              sql_type = "SERIAL PRIMARY KEY";
            }
            else if (g_strcmp0 (provider, "MySQL") == 0)
              {
                sql_type = "INT NOT NULL AUTO_INCREMENT PRIMARY KEY";
              }
            else
              {
                sql_type = "INTEGER PRIMARY KEY AUTOINCREMENT";
              }
          }
        }
      else if (g_type_is_a (prop_type, G_TYPE_DOUBLE) || g_type_is_a (prop_type, G_TYPE_FLOAT))
        {
          sql_type = "REAL";
        }
      else if (g_type_is_a (prop_type, G_TYPE_BOOLEAN))
        {
          sql_type = "BOOLEAN";
        }
      else
        {
          // Tipo desconhecido ou não mapeado (pode tratar como TEXT por segurança ou ignorar)
          sql_type = "TEXT";
        }

      // Adiciona a vírgula para separar as colunas no SQL
      if (columns_sql->len > 0)
        g_string_append (columns_sql, ", ");

      // Monta ex: "nome_da_propriedade TEXT"
      g_string_append_printf (columns_sql, "%s %s", prop_name, sql_type);
    }

  // Libera a lista gerada pelo GLib (mas não os pspecs dentro dela)
  g_free (properties);

  // result = columns_sql->str;
  // g_string_free (columns_sql, FALSE); // FALSE mantém a string interna viva para o retorno
#if GLIB_CHECK_VERSION(2, 76, 0)
  return g_string_free_and_steal (columns_sql);
#else
  gchar *res = columns_sql->str;
  g_string_free (columns_sql, FALSE);
  return res;
#endif
}

/**
 * g_orm_models_filter_get_store:
 * @object_type: the #GType of the #GOrmModels subclass to instantiate
 * @query: a #GOrmQuery containing the filter conditions
 * @context: the current #GOrmContext
 * @error: (nullable): return location for a #GError, or %NULL
 *
 * Executes a filtered SQL query and returns the results in a list store.
 *
 * This function constructs a SQL query based on the provided @query object,
 * executes it against the database connection found in @context, and populates
 * a #GListStore with newly created instances of @object_type.
 *
 * Returns: (transfer full) (type Gio.ListStore) (nullable): a newly allocated
 *   #GListStore containing #GOrmModels objects, or %NULL if an error occurs.
 **/
GListStore *
g_orm_models_filter_get_store (GType object_type, GOrmQuery *query, GOrmContext *context, GError **error)
{
  GdaSqlParser *parser;
  GdaStatement *stmt;
  GdaSet *params = NULL;
  GdaDataModel *model;

  GdaConnection *conn = g_orm_context_get_conn (context);

  gchar *sql;
  gchar *query_str;

  if (!conn)
    return NULL;

  parser = gda_connection_create_parser (conn);
  if (!parser) {
    g_set_error (error, G_KEY_FILE_ERROR, G_KEY_FILE_ERROR_NOT_FOUND, "Não foi possível criar o parser SQL");
    return NULL;
  }

  query_str = g_orm_query_to_string (query);

  if (g_orm_query_is_where (query))
    sql = g_strdup_printf ("SELECT * FROM %s WHERE %s", g_orm_models__get_table_name (object_type), query_str);
  else
    sql = g_strdup_printf ("SELECT * FROM %s %s", g_orm_models__get_table_name (object_type), query_str);

  g_free (query_str);

#ifdef DEBUG
  g_message ("FILTER SQL: %s", sql);
#endif
  stmt = gda_sql_parser_parse_string (parser, sql, NULL, error);
  g_object_unref (parser);
  g_free (sql);

  if (error && *error){
    g_message ("ERROR PARSING: %s", ((GError *)*error)->message);
    if (stmt) g_object_unref (stmt);
    return NULL;
  }

  if (stmt) {
    GListStore *store = g_list_store_new(object_type);
    GError *local_error = NULL;

    gda_statement_get_parameters (stmt, &params, &local_error);
    if (local_error) {
      g_message ("ERROR PARAMS: %s", local_error->message);
      g_clear_error (&local_error);
    }

    g_orm_query_set_params_populate (query, params);

    model = gda_connection_statement_execute_select (conn, stmt, params, error);//TODO Quando usamos operador errado o error da problema, EXEMPLO ILIKE no SQLite..., devemos filtrar isso antes
    if (error && *error) {
      g_message ("ERROR SELECT FILTER: %s", (*error)->message);
      g_object_unref (store);
      if (params) g_object_unref (params);
      g_object_unref (stmt);
      return NULL;
    }

    if (model) {
      gint rows = gda_data_model_get_n_rows (model);
      for (gint i = 0; i < rows; i++) {
        g_list_store_append (store, G_OBJECT(g_orm_models_new_with_data (object_type, i, model)) );
      }
      g_object_unref (model);
    }

    if (params) g_object_unref (params);
    g_object_unref (stmt);

    return store;
  }

  return NULL;
}

//TODO error=NULL dá error
/**
 * g_orm_models_filter_with_conn:
 * @conn: the current #GdaConnection
 * @object_type: the #GType of the #GOrmModels subclass to instantiate
 * @query: a #GOrmQuery containing the filter conditions
 * @error: (nullable): return location for a #GError, or %NULL
 *
 * Executes a filtered SQL query and returns the results in a list store.
 *
 * This function constructs a SQL query based on the provided @query object,
 * executes it against the database connection found in @context, and populates
 * a #GPtrArray with newly created instances of @object_type.
 *
 * Returns: (transfer full) (element-type Libgorm.Models) (nullable): a newly allocated
 *   #GPtrArray containing #GOrmModels objects, or %NULL if an error occurs.
 **/
GPtrArray*
g_orm_models_filter_with_conn (GdaConnection *conn, GType object_type, GOrmQuery *query, GError **error){
  GPtrArray *models = g_ptr_array_new_with_free_func(g_object_unref);
  GdaSqlParser *parser;
  GdaStatement *stmt;
  GdaSet *params = NULL;
  GdaDataModel *model;

  gchar *sql;
  gchar *query_str;

  parser = gda_connection_create_parser (conn);
  if (!parser) {
    g_set_error (error, G_KEY_FILE_ERROR, G_KEY_FILE_ERROR_NOT_FOUND, "Não foi possível criar o parser SQL");
    return models;
  }

  query_str = g_orm_query_to_string (query);

  if (g_orm_query_is_where (query))
    sql = g_strdup_printf ("SELECT * FROM %s WHERE %s", g_orm_models__get_table_name (object_type), query_str);
  else
    sql = g_strdup_printf ("SELECT * FROM %s %s", g_orm_models__get_table_name (object_type), query_str);

  g_free (query_str);

#ifdef DEBUG
  g_message ("FILTER SQL: %s", sql);
#endif
  stmt = gda_sql_parser_parse_string (parser, sql, NULL, error);
  g_object_unref (parser);
  g_free (sql);

  if (error && *error){
    g_message ("ERROR PARSING: %s", ((GError *)*error)->message);
    if (stmt) g_object_unref (stmt);
    return models;
  }

  if (stmt) {
    GError *local_error = NULL;
    gda_statement_get_parameters (stmt, &params, &local_error);
    if (local_error) {
      g_message ("ERROR PARAMS: %s", local_error->message);
      g_clear_error (&local_error);
    }

    g_orm_query_set_params_populate (query, params);

    model = gda_connection_statement_execute_select (conn, stmt, params, error);//TODO Quando usamos operador errado o error da problema, EXEMPLO ILIKE no SQLite..., devemos filtrar isso antes
    if (error && *error) {
      g_message ("ERROR SELECT FILTER: %s", (*error)->message);
      if (params) g_object_unref (params);
      g_object_unref (stmt);
      return models;
    }

    if (model) {
      gint rows = gda_data_model_get_n_rows (model);
      for (gint i = 0; i < rows; i++) {
        g_ptr_array_add (models, (gpointer) g_orm_models_new_with_data (object_type, i, model));
      }
      g_object_unref (model);
    }

    if (params) g_object_unref (params);
    g_object_unref (stmt);
  }

  return models;
}

/**
 * g_orm_models_filter_with_database:
 * @database: the current #GOrmDatabase
 * @object_type: the #GType of the #GOrmModels subclass to instantiate
 * @query: a #GOrmQuery containing the filter conditions
 * @error: (nullable): return location for a #GError, or %NULL
 *
 * Executes a filtered SQL query and returns the results in a list store.
 *
 * This function constructs a SQL query based on the provided @query object,
 * executes it against the database connection found in @context, and populates
 * a #GPtrArray with newly created instances of @object_type.
 *
 * Returns: (transfer full) (element-type Libgorm.Models) (nullable): a newly allocated
 *   #GPtrArray containing #GOrmModels objects, or %NULL if an error occurs.
 **/
GPtrArray*
g_orm_models_filter_with_database (GOrmDatabase *database, GType object_type, GOrmQuery *query, GError **error){
  GdaConnection *conn;
  GPtrArray* res;

  conn = g_orm_database_connection_open (database, error);
  if (!conn || (error && *error)) {
    return g_ptr_array_new_with_free_func(g_object_unref);
  }

  res = g_orm_models_filter_with_conn (conn, object_type, query, error);
  gda_connection_close (conn, NULL);

  return res;
}

/**
 * g_orm_models_filter:
 * @object_type: the #GType of the #GOrmModels subclass to instantiate
 * @query: a #GOrmQuery containing the filter conditions
 * @error: (nullable): return location for a #GError, or %NULL
 * @context: the current #GOrmContext
 *
 * Filters models using either an active database or connection from the context.
 *
 * Returns: (transfer full) (element-type Libgorm.Models): a newly allocated
 *   #GPtrArray containing the matching #GOrmModels objects.
 **/
GPtrArray*
g_orm_models_filter (GType object_type, GOrmQuery *query, GError **error, GOrmContext *context){
  GOrmDatabase *db;
  GdaConnection *conn;
  db = g_orm_context_get_database (context);
  conn = g_orm_context_get_conn (context);

  if (conn)
    return g_orm_models_filter_with_conn (conn, object_type, query, error);
  if (db)
    return g_orm_models_filter_with_database(db, object_type, query, error);

  return g_ptr_array_new_with_free_func(g_object_unref);
}

/**
 * g_orm_models_delete_with_query:
 * @object_type: the #GType of the #GOrmModels subclass to delete from
 * @query: a #GOrmQuery containing the deletion filter conditions
 * @error: (nullable): return location for a #GError, or %NULL
 * @context: the current #GOrmContext
 *
 * Deletes models matching the given query conditions from the database.
 *
 * This function constructs a SQL DELETE statement based on the conditions
 * in @query, checks for an active database connection or establishes one
 * from the @context, and executes the operation.
 *
 * Since: 0.1.3
 **/
void
g_orm_models_delete_with_query (GType object_type, GOrmQuery *query, GError **error, GOrmContext *context)
{
  GdaSqlParser *parser;
  GdaStatement *stmt;
  GdaSet *params = NULL;
  GdaConnection *conn;
  GOrmDatabase *db;

  gchar *sql;
  gchar *query_str;
  gboolean opening = FALSE;

  g_return_if_fail (g_type_is_a (object_type, G_ORM_TYPE_MODELS));
  g_return_if_fail (query != NULL);
  g_return_if_fail (context != NULL);

  conn = g_orm_context_get_conn (context);

  /* Se não houver uma conexão ativa no contexto, abre uma nova a partir do banco */
  if (!conn) {
    db = g_orm_context_get_database (context);
    if (!db) {
      g_set_error (error, G_KEY_FILE_ERROR, G_KEY_FILE_ERROR_NOT_FOUND,
                   "No active connection or database found in context");
      return;
    }
    conn = g_orm_database_connection_open (db, error);
    if (!conn || (error && *error)) {
      return;
    }
    opening = TRUE;
  }

  parser = gda_connection_create_parser (conn);
  if (!parser) {
    g_set_error (error, G_KEY_FILE_ERROR, G_KEY_FILE_ERROR_NOT_FOUND,
                 "Could not create SQL parser");
    if (opening) gda_connection_close (conn, NULL);
    return;
  }

  query_str = g_orm_query_to_string (query);

  /* Monta a cláusula DELETE baseada nos filtros da query */
  if (g_orm_query_is_where (query))
    sql = g_strdup_printf ("DELETE FROM %s WHERE %s", g_orm_models__get_table_name (object_type), query_str);
  else
    sql = g_strdup_printf ("DELETE FROM %s WHERE %s", g_orm_models__get_table_name (object_type), query_str);

  g_free (query_str);

#ifdef DEBUG
  g_message ("DELETE WITH QUERY SQL: %s", sql);
#endif

  stmt = gda_sql_parser_parse_string (parser, sql, NULL, error);
  g_object_unref (parser);
  g_free (sql);

  if (error && *error) {
    g_message ("ERROR PARSING DELETE SQL: %s", (*error)->message);
    if (stmt) g_object_unref (stmt);
    if (opening) gda_connection_close (conn, NULL);
    return;
  }

  if (stmt) {
    gint rows_affected;
    GError *local_error = NULL;
    gda_statement_get_parameters (stmt, &params, &local_error);
    if (local_error) {
      g_message ("ERROR PARAMS ON DELETE: %s", local_error->message);
      g_clear_error (&local_error);
    }

    /* Popula os parâmetros dinâmicos gerados pela query */
    g_orm_query_set_params_populate (query, params);

    /* Executa o comando de modificação no banco de dados */
    rows_affected = gda_connection_statement_execute_non_select (conn, stmt, params, NULL, error);

    if (rows_affected >= 0) {
#ifdef DEBUG
      g_message ("DELETE executed successfully. Rows affected: %d", rows_affected);
#endif
    }

    if (params) g_object_unref (params);
    g_object_unref (stmt);
  }

  /* Garante o fechamento seguro da conexão se ela foi aberta localmente nesta rotina */
  if (opening) {
    gda_connection_close (conn, NULL);
  }
}

gint64
g_orm_models_filter__len_with_conn (GdaConnection *conn, GType object_type, GOrmQuery *query, GError **error){
  GdaSqlParser *parser;
  GdaStatement *stmt;
  GdaSet *params = NULL;
  GdaDataModel *model;

  const GValue *len;
  gint64 count;

  gchar *sql;

  g_autofree gchar *query_str = g_orm_query_to_string (query);

  parser = gda_connection_create_parser (conn);
  if (!parser) {
    g_set_error (error, G_KEY_FILE_ERROR, G_KEY_FILE_ERROR_NOT_FOUND, "Não foi possível criar o parser SQL");
    return 0;
  }

  sql = g_strdup_printf ("SELECT COUNT(*) FROM %s WHERE %s", g_orm_models__get_table_name(object_type), query_str);
#ifdef DEBUG
  g_message ("FILTER SQL: %s", sql);
#endif
  stmt = gda_sql_parser_parse_string (parser, sql, NULL, error);
  g_object_unref (parser);
  g_free (sql);

  if (error && *error){
    g_message ("ERROR PARSING: %s", ((GError *)*error)->message);
    if (stmt) g_object_unref (stmt);
    return 0;
  }

  gda_statement_get_parameters (stmt, &params, error);
  if (error && *error) {
    g_message ("ERROR PARAMS: %s", ((GError *)*error)->message);
    g_clear_error (error);
  }

  g_orm_query_set_params_populate(query, params);

  model = gda_connection_statement_execute_select (conn, stmt, params, error);// Quando usamos operador errado o error da problema
  if (error && *error){
    g_message ("ERROR SELECT LEN: %s", ((GError *)*error)->message);
    if (model) g_object_unref (model);
    g_object_unref (stmt);
    if (params) g_object_unref (params);
    return 0;
  }

  len = gda_data_model_get_value_at(model, 0, 0, error);
  count = g_value_get_int(len);

  // Limpeza correta de recursos
  if (model) g_object_unref (model);
  if (params) g_object_unref (params);
  g_object_unref (stmt);

  return count;
}

gint64
g_orm_models_filter__len_with_database (GOrmDatabase *database, GType object_type, GOrmQuery *query, GError **error){
  GdaConnection *conn;

  guint res;
  conn = g_orm_database_connection_open (database, error);
  if (!conn || (error && *error)) {
    return 0;
  }

  res = g_orm_models_filter__len_with_conn (conn, object_type, query, error);
  gda_connection_close (conn, error);

  return res;
}

guint64
g_orm_models_filter__len (GType object_type, GOrmQuery *query, GError **error, GOrmContext *context){
  GOrmDatabase *db;
  GdaConnection *conn;
  db = g_orm_context_get_database (context);
  conn = g_orm_context_get_conn (context);

  if (conn)
    return g_orm_models_filter__len_with_conn (conn, object_type, query, error);
  if (db)
    return g_orm_models_filter__len_with_database(db, object_type, query, error);

  return 0;
}

void
g_orm_models_populate_with_data (GOrmModels *self, guint index, GdaDataModel *data, GError **error){
  g_return_if_fail (data != NULL);
  /* Preenchimento dinâmico de propriedades */
  if (data && gda_data_model_get_n_rows (data) > 0)
  {
    GParamSpec **properties;
    guint n_properties;
    GObjectClass *obj_class = G_OBJECT_GET_CLASS (self);

    properties = g_object_class_list_properties (obj_class, &n_properties);

    for (guint i = 0; i < n_properties; i++)
    {
      GParamSpec *pspec = properties[i];
      g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);
      gint in;
      const GValue *val;
      GValue target_val = G_VALUE_INIT;
      GError *local_error = NULL;

      // Ignora propriedades internas de configuração do ORM
      if (g_strcmp0 (prop_name, "table_name") == 0 || g_strcmp0 (prop_name, "model_pk") == 0)
        continue;

      // Verifica se a propriedade possui escrita pública permitida
      if (!(pspec->flags & G_PARAM_WRITABLE))
        continue;

      in = gda_data_model_get_column_index (data, prop_name);
      if (in < 0)
        continue; // Coluna não existe no retorno do banco

      val = gda_data_model_get_value_at (data, in, index, &local_error);
      if (local_error != NULL){
        g_message ("Error ao ler coluna %s: %s", prop_name, local_error->message);

        if (error && *error == NULL) {
          *error = g_error_copy (local_error);
        }
        g_clear_error (&local_error);
        // g_clear_error (error);//TODO preciso somar todos os errors em somente um
        continue;
      }

      // Se o valor retornado for nulo/vazio no banco, pula para manter o padrão do objeto
      if (!val || G_VALUE_TYPE (val) == G_TYPE_NONE || (g_strcmp0 (G_VALUE_TYPE_NAME (val), "GdaNull") == 0))
        continue;

      g_value_init (&target_val, pspec->value_type);

      if (g_value_transform (val, &target_val)) {
        // Aplica o valor tipado e convertido diretamente no objeto usando a API GValue
        g_object_set_property (G_OBJECT (self), prop_name, &target_val);
      } else {
        g_message ("Não foi possível converter tipo banco (%s) para tipo propriedade (%s) em '%s'",
                   G_VALUE_TYPE_NAME (val), G_VALUE_TYPE_NAME (&target_val), prop_name);
      }
      g_value_unset (&target_val);
    }
    g_free (properties); // g_object_class_list_properties exige liberação da array
  }
}

gpointer
g_orm_models_new_with_data (GType object_type, guint index, GdaDataModel *data)
{
  GOrmModels *model = G_ORM_MODELS (g_object_new (object_type, NULL));
  g_autoptr(GError) error = NULL;

  g_orm_models_populate_with_data (model, index, data, &error);

  return (gpointer) model;
}

gchar*
g_orm_models__get_table_name (GType object_type){
  GOrmMeta *_meta = g_orm_models_get_meta (object_type);

  if (!_meta)
    return g_strdup (g_type_name (object_type));

  // GOrmModels *model = G_ORM_MODELS ( g_object_new (object_type, NULL) );
  //gchar *res = g_strdup (g_orm_models_get_table_name(model));

  //if (!res || (g_strcmp0 (res, "")==0))
  //  return g_strdup (g_type_name(object_type));
#ifdef DEBUG
  g_message ("%s", g_orm_meta_get_table_name (_meta));
#endif
  // g_object_unref (model);
  return g_strdup (g_orm_meta_get_table_name (_meta));
}

GOrmModelsClass*
g_orm_models_get_class (GType object_type)
{
  GOrmModelsClass *klass;
  klass = (GOrmModelsClass *) g_type_class_peek (object_type);
  if (klass == NULL) {
    klass = (GOrmModelsClass *) g_type_class_ref (object_type);
  }
  return klass;
}

/**
 * g_orm_models_get_meta:
 * @object_type: the #GType of a #GOrmModels subclass
 *
 * Retrieves or initializes the metadata associated with the given model type.
 *
 * If the metadata instance does not exist yet for the class, it will be
 * dynamically created, and initialized with default values derived from the
 * type name.
 *
 * Returns: (transfer none) (nullable): the #GOrmMeta instance associated
 *   with @object_type, or %NULL if the type is invalid.
 **/
GOrmMeta *
g_orm_models_get_meta (GType object_type)
{
  GOrmModelsClass *klass;
  GOrmMeta *_meta;

  g_return_val_if_fail (g_type_is_a (object_type, G_ORM_TYPE_MODELS), NULL);

  klass = g_orm_models_get_class (object_type);

  if (klass->_meta == NULL) {
    klass->_meta = g_orm_meta_new ();

    g_orm_meta_set_table_name (klass->_meta, g_type_name (object_type));
    g_orm_meta_set_primary_key (klass->_meta, "id");
  }

  _meta = klass->_meta;

  return _meta;
}

static void
g_orm_models_populate_parameters (GOrmModels *self, GdaSet *params, GParamSpec **properties, guint n_properties, gboolean ignore_pk)
{
  GError *error = NULL;

  g_return_if_fail (self!=NULL);
  g_return_if_fail (params!=NULL);

  for (guint i = 0; i < n_properties; i++){
    GParamSpec *pspec = properties[i];
    g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);
    GdaHolder *holder;

    if (ignore_pk && g_strcmp0 (prop_name, g_orm_models_get_pk (self)) == 0)
      continue;

    if (g_strcmp0 (prop_name, "table_name") == 0 || g_strcmp0 (prop_name, "model_pk") == 0)
      continue;

    if (!(pspec->flags & G_PARAM_WRITABLE))
      continue;

    holder = gda_set_get_holder (params, prop_name);
    if (holder){
      GValue gval = G_VALUE_INIT;
      gboolean is_zero_id = FALSE;
      g_value_init (&gval, pspec->value_type);
      g_object_get_property (G_OBJECT (self), prop_name, &gval);

      // g_autofree gchar *val_str = g_strdup_value_contents (&gval);
      // g_message ("Parâmetro '%s' = %s", prop_name, val_str);
      if (g_str_has_suffix (prop_name, "_id"))
      {
        if (G_VALUE_HOLDS_INT (&gval) && g_value_get_int (&gval) == 0)
          is_zero_id = TRUE;
        else if (G_VALUE_HOLDS_UINT (&gval) && g_value_get_uint (&gval) == 0)
          is_zero_id = TRUE;
        else if (G_VALUE_HOLDS_INT64 (&gval) && g_value_get_int64 (&gval) == 0)
          is_zero_id = TRUE;
        else if (G_VALUE_HOLDS_UINT64 (&gval) && g_value_get_uint64 (&gval) == 0)
          is_zero_id = TRUE;
      }

      if (is_zero_id)
      {
        // g_message ("-> Convertendo '%s' (tipo %s) para NULL", prop_name, G_VALUE_TYPE_NAME (&gval));
        gda_holder_set_not_null (holder, FALSE);
        gda_holder_set_value (holder, NULL, &error);
      }
      else
      {
        gda_holder_set_value (holder, &gval, &error);
      }
      g_value_unset (&gval);

      if (error){
        g_message ("Erro ao setar valor do parametro '%s': %s", prop_name, error->message);
        g_clear_error (&error);
      }
    }
  }
}

static gchar*
_g_param_spec_get_name_fixme_db (GParamSpec *pspec)
{
  const gchar* str = g_param_spec_get_name (pspec);
  gchar *tmp = g_strdup (str);
  g_strdelimit (tmp, "-", '_');
  return tmp;
}

static gboolean
_g_orm_is_integer_type (GType type)
{
  return g_type_is_a (type, G_TYPE_INT) ||
         g_type_is_a (type, G_TYPE_UINT) ||
         g_type_is_a (type, G_TYPE_INT64) ||
         g_type_is_a (type, G_TYPE_UINT64) ||
         g_type_is_a (type, G_TYPE_LONG);
}


/* Class Models */
void
g_orm_models_class_set_primary_key (GOrmModelsClass *klass, const gchar* pk)
{
  if (!klass->_meta)
    klass->_meta = g_orm_meta_new ();
  g_orm_meta_set_primary_key (klass->_meta, pk);
}

const gchar*
g_orm_models_class_get_primary_key (GOrmModelsClass *klass)
{

  g_return_val_if_fail (klass!=NULL, NULL);

  if (!klass->_meta)
    klass->_meta = g_orm_meta_new ();

  return g_orm_meta_get_primary_key (klass->_meta);
}

void
g_orm_models_class_set_table_name (GOrmModelsClass *klass, const gchar* tb_name)
{
  if (!klass->_meta)
    klass->_meta = g_orm_meta_new ();
  g_orm_meta_set_table_name (klass->_meta, tb_name);
}
