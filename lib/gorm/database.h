/* database.h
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
#include <glib.h>

#include <libgda/libgda.h>

G_BEGIN_DECLS

#define G_ORM_DATABASE_PROVIDER_POSTGRESQL "PostgreSQL"
#define G_ORM_DATABASE_PROVIDER_SQLITE "SQLite"
#define G_ORM_DATABASE_PROVIDER_MYSQL "MySQL"
#define G_ORM_DATABASE_PROVIDER_ORACLE "Oracle"
#define G_ORM_DATABASE_PROVIDER_FIREBIRD "Firebird"
#define G_ORM_DATABASE_PROVIDER_BDB "Berkeley-DB"
#define G_ORM_DATABASE_PROVIDER_JDBC "Jdbc"
#define G_ORM_DATABASE_PROVIDER_LDAP "Ldap"
#define G_ORM_DATABASE_PROVIDER_WEB "Web"
#define G_ORM_DATABASE_PROVIDER_MSACCESS "MSAccess"

#define G_TYPE_ORM_DATABASE                         (g_orm_database_get_type ())

typedef struct _GOrmDatabasePrivate                         GOrmDatabasePrivate;
typedef struct _GOrmDatabaseClass                           GOrmDatabaseClass;

G_DECLARE_DERIVABLE_TYPE (GOrmDatabase, g_orm_database, G_ORM, DATABASE, GObject)

struct _GOrmDatabaseClass
{
  /*< private >*/
  GObjectClass parent_class;

};


GOrmDatabase*
g_orm_database_new (const gchar *provider,
                    const gchar *host, const gchar *port,
                    const gchar *username, const gchar *password);

GOrmDatabase*
g_orm_database_new_with_ini (const gchar* filename);

GOrmDatabase*
g_orm_database_new_and_create_with_ini (const gchar* filename,
                                        const gchar *db_name,
                                        GError **error);

gchar*
g_orm_database_get_provider (GOrmDatabase *database);
gchar*
g_orm_database_get_host (GOrmDatabase *database);
gchar*
g_orm_database_get_port (GOrmDatabase *database);
gchar*
g_orm_database_get_auth_username (GOrmDatabase *database);
gchar*
g_orm_database_get_auth_password (GOrmDatabase *database);

gchar*
g_orm_database_get_db_name (GOrmDatabase *database);
void
g_orm_database_set_db_name (GOrmDatabase *database, const gchar *db_name);


gchar*
g_orm_database_connection_get_string (GOrmDatabase *database);
gchar*
g_orm_database_connection_auth_get_string (GOrmDatabase *database);


GdaConnection*
g_orm_database_connection_open (GOrmDatabase *database, GError **error);// TODO remove return GdaConnection*
gboolean
g_orm_database_connection_close (GOrmDatabase *database, GError **error);

gboolean
g_orm_database_transaction_open (GOrmDatabase *database, GError **error);
void
g_orm_database_transaction_commit (GOrmDatabase *database, GError **error);
void
g_orm_database_transaction_rollback (GOrmDatabase *database, GError **error);

void
g_orm_database_file_read (GOrmDatabase *database, const gchar* filename,
                          GError **error);
void
g_orm_database_file_save(GOrmDatabase *database, const gchar* filename,
                         GError **error);
void
g_orm_database_create (GOrmDatabase *database, const gchar *db_name, GError **error);
void
g_orm_database_drop (GOrmDatabase *database, const gchar *db_name, GError **error);


const gchar * const    *
g_orm_database_get_dbs (GOrmDatabase *database, GError **error);

G_END_DECLS
