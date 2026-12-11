/* batch.h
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

#include "batch.h"

#include "../database.h"
#include "../context.h"

void
g_orm_batch_process_file (gchar *filename, GOrmContext *context, GError **error)
{
  gchar *sql_content = NULL;
  gsize length = 0;

  GOrmDatabase *database = g_orm_context_get_database (context);
  GdaConnection *conn;

  GdaSqlParser *parser;
  GdaBatch *batch;
  GSList *results;

  if (!database)
    return;

  conn = g_orm_database_connection_open (database, error);
  g_orm_context_add_conn (context, conn);

  if ((error && *error) || !conn)
    return;

  if (!g_file_get_contents(filename, &sql_content, &length, error)) {
      return;
  }

  /* 3. Cria o Parser de SQL para interpretar a string */
  parser = gda_connection_create_parser(conn);
  if (!parser) {
      parser = gda_sql_parser_new();
  }

  /* 4. Trata o conteúdo como um lote (Batch) de múltiplos comandos DDL */
  batch = gda_sql_parser_parse_string_as_batch(parser, sql_content, NULL, error);
  g_free(sql_content); /* Libera a memória do conteúdo do arquivo lido */
  g_object_unref(parser);

  if (!batch) {
      return;
  }

  /* 5. Executa todas as instruções do arquivo create.sql no banco */
  results = gda_connection_batch_execute (conn, batch, NULL, GDA_STATEMENT_MODEL_RANDOM_ACCESS, error);
  g_object_unref(batch);

  if (!results && error) {
      return;
  }

  /* Limpa a lista de resultados retornados pela execução em lote */
  if (results) {
      g_slist_free_full(results, g_object_unref);
  }
}
