/* database.c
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

#define G_LOG_DOMAIN "G_ORM_DATABASE"

#include "database.h"

#include <glib.h>
#include <libgda/libgda.h>


struct _GOrmDatabasePrivate
{
  gchar  *provider;

  gchar  *host;
  gchar  *port;

  gchar  *username;
  gchar  *password;

  gchar  *db_name;
  GdaConnection *conn;
};

enum
{
  PROP_0,
  PROP_PROVIDER,
  PROP_HOST,
  PROP_PORT,
  PROP_USERNAME,
  PROP_PASSWORD,
  PROP_DB_NAME,
  N_PROPERTIES
};

static GMutex gda_global_worker_mutex;

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

G_DEFINE_TYPE_WITH_PRIVATE (GOrmDatabase, g_orm_database, G_TYPE_OBJECT)

static GKeyFile*
_get_file_conf(const gchar *filename, GError **error);

static void
g_orm_database_set_property (GObject      *object,
                             guint         property_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  GOrmDatabase *self = G_ORM_DATABASE (object);
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (self);
  gboolean changed = FALSE;

  // Congela as notificações temporariamente
  g_object_freeze_notify (object);

  switch (property_id)
    {
    case PROP_PROVIDER:
      if (g_strcmp0 (priv->provider, g_value_get_string (value)) != 0)
        {
          g_free (priv->provider);
          priv->provider = g_value_dup_string (value);
          changed = TRUE;
        }
      break;
    case PROP_HOST:
      if (g_strcmp0 (priv->host, g_value_get_string (value)) != 0)
        {
          g_free (priv->host);
          priv->host = g_value_dup_string (value);
          changed = TRUE;
        }
      break;
    case PROP_PORT:
      if (g_strcmp0 (priv->port, g_value_get_string (value)) != 0)
        {
          g_free (priv->port);
          priv->port = g_value_dup_string (value);
          changed = TRUE;
        }
      break;
    case PROP_USERNAME:
      if (g_strcmp0 (priv->username, g_value_get_string (value)) != 0)
        {
          g_free (priv->username);
          priv->username = g_value_dup_string (value);
          changed = TRUE;
        }
      break;
    case PROP_PASSWORD:
      if (g_strcmp0 (priv->password, g_value_get_string (value)) != 0)
        {
          g_free (priv->password);
          priv->password = g_value_dup_string (value);
          changed = TRUE;
        }
      break;
    case PROP_DB_NAME:
      if (g_strcmp0 (priv->db_name, g_value_get_string (value)) != 0)
        {
          g_free (priv->db_name);
          g_orm_database_set_db_name ( self, g_value_dup_string (value) );
          //priv->db_name = g_value_dup_string (value);
          //changed = TRUE;
        }
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }

  // Se o valor mudou, descongela e emite o sinal "notify::nome-da-propriedade"
  if (changed)
    g_object_notify_by_pspec (object, pspec);

  g_object_thaw_notify (object);
}

static void
g_orm_database_get_property (GObject    *object,
                             guint       property_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
  GOrmDatabase *self = G_ORM_DATABASE (object);
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (self);

  switch (property_id)
    {
    case PROP_PROVIDER:
      g_value_set_string (value, priv->provider);
      break;
    case PROP_HOST:
      g_value_set_string (value, priv->host);
      break;
    case PROP_PORT:
      g_value_set_string (value, priv->port);
      break;
    case PROP_USERNAME:
      g_value_set_string (value, priv->username);
      break;
    case PROP_PASSWORD:
      g_value_set_string (value, priv->password);
      break;
    case PROP_DB_NAME:
      g_value_set_string (value, g_orm_database_get_db_name (self));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
g_orm_database_finalize (GObject *object)
{
  GOrmDatabase *self = G_ORM_DATABASE (object);
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (self);

  g_free (priv->host);
  g_free (priv->port);
  g_free (priv->username);
  g_free (priv->password);
  g_free (priv->db_name);

  G_OBJECT_CLASS (g_orm_database_parent_class)->finalize (object);
}

static void
g_orm_database_init (GOrmDatabase *self)
{
  // GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (self);
}

static void
g_orm_database_class_init (GOrmDatabaseClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  object_class->finalize = g_orm_database_finalize;
  object_class->set_property = g_orm_database_set_property;
  object_class->get_property = g_orm_database_get_property;

  properties[PROP_PROVIDER] =
    g_param_spec_string ("provider", "Provider", "Database Provider",
                         NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT);
  properties[PROP_HOST] =
    g_param_spec_string ("host", "Host", "Database host address",
                         NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT);

  properties[PROP_PORT] =
    g_param_spec_string ("port", "Port", "Database port",
                         NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT);

  properties[PROP_USERNAME] =
    g_param_spec_string ("username", "Username", "Database username",
                         NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT);

  properties[PROP_PASSWORD] =
    g_param_spec_string ("password", "Password", "Database password",
                         NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT);

  properties[PROP_DB_NAME] =
    g_param_spec_string ("db-name", "Database Name", "Name of the database",
                         NULL, G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

GOrmDatabase*
g_orm_database_new (const gchar *provider,
                    const gchar *host, const gchar *port,
                    const gchar *username, const gchar *password)
{
  return g_object_new (G_TYPE_ORM_DATABASE,
                       "provider", provider,
                       "host", host,
                       "port", port,
                       "username", username,
                       "password", password,
                       NULL);
}


GOrmDatabase*
g_orm_database_new_with_ini (const gchar* filename) {
  GOrmDatabase* db;
  GKeyFile* file;
  GError *error = NULL;
  gchar *provider, *host, *port, *username, *password;

  if (!g_file_test (filename, G_FILE_TEST_IS_REGULAR)){
    g_warning("Error ao encontrar o arquivo INI: %s", filename);
    return g_object_new (G_TYPE_ORM_DATABASE,
                     "provider", "PostgreSQL",
                     "host", "localhost",
                     "port", "5432",
                     "username", "postgres",
                     "password", "postgres",
                     NULL);
  }

  file = _get_file_conf(filename, &error);
  if (error != NULL){
    g_warning("Error ao carregar o arquivo INI: %s", error->message);
    return g_object_new (G_TYPE_ORM_DATABASE,
                       "provider", "PostgreSQL",
                       "host", "localhost",
                       "port", "5432",
                       "username", "postgres",
                       "password", "postgres",
                       NULL);
  }

  provider = g_key_file_get_string (file, "CONNECTION", "provider", NULL);
  host     = g_key_file_get_string (file, "CONNECTION", "host", NULL);
  port     = g_key_file_get_string (file, "CONNECTION", "port", NULL);
  username = g_key_file_get_string (file, "CONNECTION", "username", NULL);
  password = g_key_file_get_string (file, "CONNECTION", "password", NULL);

  db = g_object_new (g_orm_database_get_type (),
                     "provider", provider ? provider : "PostgreSQL",
                     "host",     host     ? host     : "localhost",
                     "port",     port     ? port     : "5432",
                     "username", username ? username : "postgres",
                     "password", password ? password : "postgres",//TODO add ValueSign
                     NULL);


  if (g_strcmp0 (provider, "PostgreSQL")==0) {
    g_orm_database_set_db_name (db, "postgres");
  } else if (g_strcmp0 (provider, "MySQL")==0) {
    g_orm_database_set_db_name (db, "mysql");
  } else if (g_strcmp0 (provider, "SQLServer")==0) {
    g_orm_database_set_db_name (db, "sqldb");
  } else if (g_strcmp0 (provider, "Oracle")==0) {
    g_orm_database_set_db_name (db, "oracle");
  }

  g_free (provider);
  g_free (host);
  g_free (port);
  g_free (username);
  g_free (password);
  g_key_file_free(file);// Precisamos sempre limpar
  return db;
}

GOrmDatabase*
g_orm_database_new_and_create_with_ini (const gchar* filename,
                                        const gchar *db_name,
                                        GError **error)
{
  GOrmDatabase *database = g_orm_database_new_with_ini (filename);
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);

  if (g_strcmp0 (priv->provider, G_ORM_DATABASE_PROVIDER_POSTGRESQL) == 0) {
    g_orm_database_set_db_name (database, "postgres");
  } else if (g_strcmp0 (priv->provider, G_ORM_DATABASE_PROVIDER_MYSQL) == 0) {
    g_orm_database_set_db_name (database, "mysql");
  } else if (g_strcmp0 (priv->provider, "SQLServer") == 0) {
    g_orm_database_set_db_name (database, "sqldb");
  } else if (g_strcmp0 (priv->provider, G_ORM_DATABASE_PROVIDER_ORACLE) == 0) {
    g_orm_database_set_db_name (database, "oracle");
  }

  g_orm_database_create (database, db_name, error);

  return database;
}

gchar*
g_orm_database_get_provider (GOrmDatabase *database){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  return priv->provider;
}

gchar*
g_orm_database_get_host (GOrmDatabase *database){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  return priv->host;
}

gchar*
g_orm_database_get_port (GOrmDatabase *database){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  return priv->port;
}

gchar*
g_orm_database_get_auth_username (GOrmDatabase *database){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  return priv->username;
}

gchar*
g_orm_database_get_auth_password (GOrmDatabase *database){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  return priv->password;
}

gchar*
g_orm_database_get_db_name (GOrmDatabase *database){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  return priv->db_name;
}

void
g_orm_database_set_db_name (GOrmDatabase *database, const gchar *db_name){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);

  if (priv->db_name!=NULL)
    g_free (priv->db_name);

  priv->db_name = g_strdup (db_name);
  g_object_notify_by_pspec (G_OBJECT (database), properties[PROP_DB_NAME]);
}

gchar*
g_orm_database_connection_get_string (GOrmDatabase *database)
{
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  if ( g_strcmp0 (priv->provider, G_ORM_DATABASE_PROVIDER_SQLITE) != 0 )
    return g_strdup_printf ("HOST=%s;PORT=%s;DB_NAME=%s",
                            priv->host ? priv->host : "",
                            priv->port ? priv->port : "",
                            priv->db_name ? priv->db_name : "");
  else
    return g_strdup_printf ("DB_DIR=%s;DB_NAME=%s",
                            priv->host ? priv->host : "",
                            priv->db_name ? priv->db_name : "");
}

gchar*
g_orm_database_connection_auth_get_string (GOrmDatabase *database)
{
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  return g_strdup_printf ("USERNAME=%s;PASSWORD=%s",
                          priv->username ? priv->username : "",
                          priv->password ? priv->password : "");
}

/**
 * g_orm_database_connection_open:
 * @database: a #GOrmDatabase
 * @error: a #GError
 *
 * Opens and returns an active database connection.
 *
 * Returns: (transfer none): a #GdaConnection associated with this database.
 */
GdaConnection*
g_orm_database_connection_open (GOrmDatabase *database, GError **error)
{
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  gchar *conn_str;// = g_orm_database_connection_get_string (database);
  gchar *auth_str;// = g_orm_database_connection_auth_get_string (database);

  if (priv->conn)
    return priv->conn;
  conn_str = g_orm_database_connection_get_string (database);
  auth_str = g_orm_database_connection_auth_get_string (database);

#ifdef DEBUG
  g_message ("DEBUG OPEN: conn_str: %s", conn_str ? conn_str : "NULL");
  g_message ("DEBUG OPEN: auth_str: %s", auth_str ? auth_str : "NULL");
#endif

  g_mutex_lock (&gda_global_worker_mutex);
  priv->conn = gda_connection_open_from_string (
        priv->provider,
        conn_str,
        auth_str,
        GDA_CONNECTION_OPTIONS_NONE,
        error
  );
  g_mutex_unlock (&gda_global_worker_mutex);

#ifdef DEBUG
  g_message ("DEBUG OPEN: Chamando gda_connection_open_from_string...");
#endif
  g_message ("Connecting DATABASE... %s", conn_str ? conn_str : "NULL");
  //g_message ("Connecting DATABASE... %s %s", conn_str ? conn_str : "NULL", auth_str ? auth_str : "NULL");

  g_free (conn_str);
  g_free (auth_str);
  return priv->conn;
}

gboolean
g_orm_database_connection_close (GOrmDatabase *database, GError **error)
{
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  gda_connection_close (priv->conn, error);
  if (error && *error)
    return FALSE;
  priv->conn = NULL;
  return TRUE;
}

gboolean
g_orm_database_transaction_open (GOrmDatabase *database, GError **error)
{
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  if (!priv->conn)
    return FALSE;
  return gda_connection_begin_transaction (priv->conn, NULL, GDA_TRANSACTION_ISOLATION_UNKNOWN, error);
}

void
g_orm_database_transaction_commit (GOrmDatabase *database, GError **error)
{
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  if (!priv->conn)
    return;
  gda_connection_commit_transaction (priv->conn, NULL, error);
}

void
g_orm_database_transaction_rollback (GOrmDatabase *database, GError **error)
{
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  if (!priv->conn)
    return;
  gda_connection_rollback_transaction (priv->conn, NULL, error);
}

static GKeyFile*
_get_file_conf(const gchar *filename, GError **error){
  GKeyFile* file = g_key_file_new();
  if (!g_key_file_load_from_file(file, filename, G_KEY_FILE_KEEP_COMMENTS, error)) {
    //g_warning("Error ao carregar o arquivo: %s", ((GError*)*error)->message);
    g_key_file_free (file);
    return NULL;
  }
  return file;
}

void
g_orm_database_file_save(GOrmDatabase *database, const gchar* filename, GError **error){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  gsize length;
  gchar *data;
  GKeyFile *file;

  file = _get_file_conf (filename, error);
  if (!file) return;

  g_key_file_set_string (file, "CONNECTION", "provider", priv->provider ? priv->provider : "");
  g_key_file_set_string (file, "CONNECTION", "host", priv->host ? priv->host : "");
  g_key_file_set_string (file, "CONNECTION", "port", priv->port ? priv->port : "");
  g_key_file_set_string (file, "CONNECTION", "username", priv->username ? priv->username : "");
  g_key_file_set_string (file, "CONNECTION", "password", priv->password ? priv->password : "");

  data = g_key_file_to_data (file, &length, NULL);
  g_file_set_contents (filename, data, length, error);

  g_free (data);
  g_key_file_free (file);
}

void
g_orm_database_file_read (GOrmDatabase *database, const gchar* filename, GError **error){
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  GKeyFile* file;

  if (!g_file_test (filename, G_FILE_TEST_IS_REGULAR)){
      priv->host = (gchar*) "localhost";
      priv->port = (gchar*) "5432";
      priv->username = (gchar*) "postgres";
      priv->password = (gchar*) "postgres";
      return;
  }
  file = _get_file_conf(filename, error);
  if (file == NULL || (error && *error)) {
    if (file) g_key_file_free (file);
    return;
  }

  priv->provider = g_key_file_get_string(file, "CONNECTION", "provider", error);
  priv->host = g_key_file_get_string(file, "CONNECTION", "host", error);
  priv->port = g_key_file_get_string(file, "CONNECTION", "port", error);
  priv->username = g_key_file_get_string(file, "CONNECTION", "username", error);
  priv->password = g_key_file_get_string(file, "CONNECTION", "password", error);//TODO add ValueSign
  g_key_file_free(file);// Precisamos sempre limpar

}


const gchar * const    *
g_orm_database_get_dbs (GOrmDatabase *database, GError **error)
{
  GOrmDatabasePrivate *priv = g_orm_database_get_instance_private (database);
  const gchar **array;
  const gchar *sql = "";
  GdaConnection *conn = NULL;
  GdaDataModel *data_model;
  guint n_rows;

  if (g_strcmp0 (priv->provider, G_ORM_DATABASE_PROVIDER_POSTGRESQL)==0) {
    g_orm_database_set_db_name (database, "postgres");
    sql = "SELECT datname FROM pg_database WHERE datistemplate=False;";
  } else if (g_strcmp0 (priv->provider, G_ORM_DATABASE_PROVIDER_MYSQL)==0) {
    sql = "SHOW DATABASES;";
  } else if (g_strcmp0 (priv->provider, "SQLServer")==0) {
    sql = "SELECT name FROM sys.databases;";
  } else if (g_strcmp0 (priv->provider, G_ORM_DATABASE_PROVIDER_ORACLE)==0) {
    sql = "SELECT name FROM v$database;";
  }
  conn = g_orm_database_connection_open (database, error);

  if (error && *error != NULL){
    // g_print("Error na conexão: %s\n", ((GError*)*error)->message);
    array = g_new(const gchar *, 2);
    array[0] = "";
    array[1] = NULL;
    return array;
  }

  data_model = gda_connection_execute_select_command(conn, sql, error);
  if (!data_model) {
    g_print("Error ao executar consulta: %s\n", ((GError*)*error)->message);
    array = g_new(const gchar *, 2);
    array[0] = "";
    array[1] = NULL;

    gda_connection_close (conn, error);
    return array;
  }


  n_rows = gda_data_model_get_n_rows (data_model);
  array = g_new(const gchar *, n_rows+1);

  for (guint row=0; row < n_rows; row++ ){
    const GValue *val = gda_data_model_get_value_at (data_model, 0, row, error);
    if (val && G_VALUE_HOLDS_STRING(val)) {
      array[row] = g_value_get_string(val);
    }else
      array[row] = "";
  }

  array[n_rows] = NULL;

  gda_connection_close (conn, error);
  g_object_unref(conn);

  g_object_unref (data_model);

  return array;
}

void
g_orm_database_create (GOrmDatabase *database, const gchar *db_name, GError **error)
{
  GdaSqlParser *parser;
  GdaStatement *stmt;
  GdaConnection *conn = NULL;
  gchar *sql;

  g_return_if_fail (database != NULL);

  g_clear_error (error);

  conn = g_orm_database_connection_open (database, error);

  if (error && *error) {
    g_print ("Erro ao conectar: %s\n", (*error)->message);
    return;
  }

  parser = gda_server_provider_create_parser (gda_connection_get_provider (conn), conn);
  if (!parser) {
    // Caso o provedor não forneça um parser específico, usamos o padrão
    parser = gda_sql_parser_new ();
  }


  // 2. Analisar a string SQL e transformá-la em um GdaStatement
  sql  = g_strdup_printf ("CREATE DATABASE \"%s\";", db_name);
  stmt = gda_sql_parser_parse_string (parser, sql, NULL, error);

  // Sempre limpe o parser quando não precisar mais dele
  g_object_unref (parser);
  g_free (sql);

  if (!stmt && (error && *error)) {
    g_print ("Erro ao analisar a query SQL: %s\n", (*error)->message);
    return;
  }

  gda_connection_statement_execute_non_select (conn, stmt, NULL, NULL, error);

  if (error && *error) {
    g_print ("Erro ao executar o comando: %s\n", (*error)->message);
    gda_connection_close (conn, error);
    g_object_unref (stmt);
    return;
  }

  g_orm_database_set_db_name (database, db_name);

  gda_connection_close (conn, error);
  g_object_unref (stmt);
  // g_object_unref(conn);
}

void
g_orm_database_drop (GOrmDatabase *database, const gchar *db_name, GError **error){
  GdaSqlParser *parser;
  GdaStatement *stmt;
  GdaConnection *conn = NULL;
  gchar *sql;

  g_return_if_fail (database != NULL);

  g_clear_error (error);

  conn = g_orm_database_connection_open (database, error);

  if (error && *error) {
    g_print ("Erro ao conectar: %s\n", (*error)->message);
    return;
  }

  parser = gda_server_provider_create_parser (gda_connection_get_provider (conn), conn);
  if (!parser) {
    // Caso o provedor não forneça um parser específico, usamos o padrão
    parser = gda_sql_parser_new ();
  }


  // 2. Analisar a string SQL e transformá-la em um GdaStatement
  sql  = g_strdup_printf ("DROP DATABASE \"%s\";", db_name);
  stmt = gda_sql_parser_parse_string (parser, sql, NULL, error);

  // Sempre limpe o parser quando não precisar mais dele
  g_object_unref (parser);
  g_free (sql);

  if (!stmt && (error && *error)) {
    g_print ("Erro ao analisar a query SQL: %s\n", (*error)->message);
    return;
  }

  gda_connection_statement_execute_non_select (conn, stmt, NULL, NULL, error);

  if (error && *error) {
    g_print ("Erro ao executar o comando: %s\n", (*error)->message);
    gda_connection_close (conn, error);
    g_object_unref (stmt);
    return;
  }

  g_orm_database_set_db_name (database, db_name);

  gda_connection_close (conn, error);
  g_object_unref (stmt);
  // g_object_unref(conn);
}

