/* import_export.c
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

#include "import_export.h"
#include "../models.h"


static gchar* _g_param_spec_get_name_fixme_db (GParamSpec *pspec);

static gchar**
g_orm_csv_parser (const gchar *line, gchar delimitador)
{
  GPtrArray *tokens;
  GString *current_token;
  gboolean inside_quotes;
  gchar *token_str0;
  if (line == NULL) return NULL;

  tokens = g_ptr_array_new();
  current_token = g_string_new("");
  inside_quotes = FALSE;

  for (int i = 0; line[i] != '\0'; i++) {
    gchar c = line[i];

    if (c == '"') {
      inside_quotes = !inside_quotes;
      continue;
    }
    else if (c == delimitador && !inside_quotes) {
      gchar *token_str = g_strstrip(g_strdup(current_token->str));
      g_ptr_array_add(tokens, token_str);
      g_string_assign(current_token, "");
    }
    else {
      g_string_append_c(current_token, c);
    }
  }

  token_str0 = g_strstrip(g_strdup(current_token->str));
  g_ptr_array_add(tokens, token_str0);
  g_ptr_array_add(tokens, NULL);

  g_string_free(current_token, TRUE);
  return (gchar**) g_ptr_array_free(tokens, FALSE);
}

static GHashTable*
g_orm_import_get_headers (gchar *line, gchar delimitador)
{
  GHashTable *headers = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
  gchar **tokens;
  gchar *clean_line;

  if (line == NULL || line[0] == '\0')
    return NULL;

  clean_line = line;
  if ((guchar)line[0] == 0xEF && (guchar)line[1] == 0xBB && (guchar)line[2] == 0xBF) {
    clean_line = line + 3;
  }

  tokens = g_orm_csv_parser(clean_line, delimitador);

  for (int j = 0; tokens[j] != NULL; j++) {
    g_hash_table_insert(headers, g_strdup(tokens[j]), GINT_TO_POINTER(j+1));
  }
  g_strfreev(tokens);
  return headers;
}

static gchar*
g_orm_import_get_value (gchar *line, const gchar *field, GHashTable *headers, gchar delimitador){
  gchar **tokens;
  gpointer key = g_hash_table_lookup (headers, field);
  int ikey;
  gchar* value = NULL;

  if (key == NULL)
    return NULL;

  tokens = g_orm_csv_parser(line, delimitador);

  if (g_strv_length(tokens) <= 0){
    g_strfreev(tokens);
    return NULL;
  }

  ikey = GPOINTER_TO_INT(key) - 1;

  if (ikey >= 0 && ikey < g_strv_length(tokens)) {
    value = g_strdup(tokens[ikey]);
  } else {
    value = g_strdup("");
  }

  g_strfreev(tokens);
  return value;
}

/**
 * g_orm_set_object_property_from_string: (skip)
 *
 * Converte a string obtida do CSV para o tipo nativo do GParamSpec e injeta no GObject usando GValue.
 */
static void
g_orm_set_object_property_from_string (GObject *object, GParamSpec *pspec, const gchar *str_value)
{
  GValue gval = G_VALUE_INIT;
  GType type = G_PARAM_SPEC_VALUE_TYPE (pspec);

  // Inicializa o GValue com o tipo exato exigido pela propriedade do objeto
  g_value_init (&gval, type);

  // Se o valor no CSV for nulo ou vazio, define um valor padrão seguro
  if (str_value == NULL || str_value[0] == '\0') {
    if (G_VALUE_HOLDS_STRING (&gval)) {
      g_value_set_string (&gval, "");
    } else {
      // Para números e booleanos, inicializa com zero/falso implicitamente
      g_value_reset (&gval);
    }
  }
  else {
    // MAPEAMENTO DINÂMICO DE TIPOS
    if (G_VALUE_HOLDS_STRING (&gval)) {
      g_value_set_string (&gval, str_value);
    }
    else if (G_VALUE_HOLDS_INT (&gval)) {
      g_value_set_int (&gval, atoi (str_value));
    }
    else if (G_VALUE_HOLDS_UINT (&gval)) {
      g_value_set_uint (&gval, (guint) strtoul (str_value, NULL, 10));
    }
    else if (G_VALUE_HOLDS_LONG (&gval)) {
      g_value_set_long (&gval, strtol (str_value, NULL, 10));
    }
    else if (G_VALUE_HOLDS_ULONG (&gval)) {
      g_value_set_ulong (&gval, strtoul (str_value, NULL, 10));
    }
    else if (G_VALUE_HOLDS_INT64 (&gval)) {
      g_value_set_int64 (&gval, g_ascii_strtoll (str_value, NULL, 10));
    }
    else if (G_VALUE_HOLDS_UINT64 (&gval)) {
      g_value_set_uint64 (&gval, g_ascii_strtoull (str_value, NULL, 10));
    }
    else if (G_VALUE_HOLDS_BOOLEAN (&gval)) {
      gboolean bool_val = (g_ascii_strcasecmp (str_value, "true") == 0 ||
                           strcmp (str_value, "1") == 0 ||
                           g_ascii_strcasecmp (str_value, "yes") == 0);
      g_value_set_boolean (&gval, bool_val);
    }
    else if (G_VALUE_HOLDS_FLOAT (&gval)) {
      g_value_set_float (&gval, (gfloat) g_ascii_strtod (str_value, NULL));
    }
    else if (G_VALUE_HOLDS_DOUBLE (&gval)) {
      g_value_set_double (&gval, g_ascii_strtod (str_value, NULL));
    }
    else {
      g_warning ("Tipo de propriedade '%s' não suportado no Parser: %s",
                 g_param_spec_get_name (pspec), g_type_name (type));
      g_value_unset (&gval);
      return;
    }
  }

  // Injeta o valor tipado diretamente na estrutura de memória do objeto
  g_object_set_property (object, g_param_spec_get_name (pspec), &gval);

  // Limpa o container GValue
  g_value_unset (&gval);
}

static gchar*
g_orm_value_to_csv_string (const GValue *gval)
{
  gchar *raw_str = NULL;

  if (G_VALUE_HOLDS_STRING (gval)) {
    const gchar *s = g_value_get_string (gval);
    raw_str = s ? g_strdup (s) : g_strdup ("");
  }
  else if (G_VALUE_HOLDS_INT (gval)) {
    raw_str = g_strdup_printf ("%d", g_value_get_int (gval));
  }
  else if (G_VALUE_HOLDS_UINT (gval)) {
    raw_str = g_strdup_printf ("%u", g_value_get_uint (gval));
  }
  else if (G_VALUE_HOLDS_LONG (gval)) {
    raw_str = g_strdup_printf ("%ld", g_value_get_long (gval));
  }
  else if (G_VALUE_HOLDS_ULONG (gval)) {
    raw_str = g_strdup_printf ("%lu", g_value_get_ulong (gval));
  }
  else if (G_VALUE_HOLDS_INT64 (gval)) {
    raw_str = g_strdup_printf ("%" G_GINT64_FORMAT, g_value_get_int64 (gval));
  }
  else if (G_VALUE_HOLDS_UINT64 (gval)) {
    raw_str = g_strdup_printf ("%" G_GUINT64_FORMAT, g_value_get_uint64 (gval));
  }
  else if (G_VALUE_HOLDS_BOOLEAN (gval)) {
    raw_str = g_strdup (g_value_get_boolean (gval) ? "1" : "0");
  }
  else if (G_VALUE_HOLDS_FLOAT (gval)) {
    gchar buf[G_ASCII_DTOSTR_BUF_SIZE];
    g_ascii_dtostr (buf, sizeof (buf), (gdouble) g_value_get_float (gval));
    raw_str = g_strdup (buf);
  }
  else if (G_VALUE_HOLDS_DOUBLE (gval)) {
    gchar buf[G_ASCII_DTOSTR_BUF_SIZE];
    g_ascii_dtostr (buf, sizeof (buf), g_value_get_double (gval));
    raw_str = g_strdup (buf);
  }
  else {
    // Tipo desconhecido ou não primitivo (ex: ponteiros complexos)
    raw_str = g_strdup ("");
  }

  // Verifica se o texto precisa de aspas protetoras (se contiver vírgula, aspas ou nova linha)
  if (strchr (raw_str, ',') != NULL || strchr (raw_str, '\n') != NULL || strchr (raw_str, '"') != NULL) {
    GString *escaped = g_string_new ("\"");

    for (int i = 0; raw_str[i] != '\0'; i++) {
      if (raw_str[i] == '"') {
        g_string_append (escaped, "\"\""); // Escapa aspas duplicando-as, conforme padrão CSV
      } else {
        g_string_append_c (escaped, raw_str[i]);
      }
    }
    g_string_append_c (escaped, '"');
    g_free (raw_str);
    return g_string_free (escaped, FALSE);
  }

  return raw_str;
}

void
g_orm_import_forced_insert (GType object_type, gchar *file, gboolean forced, GOrmContext *context, GError **error)
{
  GHashTable *headers = NULL;
  gchar *contents = NULL;
  gchar **lines;
  guint total_linhas;

  GPtrArray *lines_array;
  gchar *start;
  gchar *p;
  gboolean inside_quotes = FALSE;

  GObjectClass *obj_class;
  guint n_properties;
  GParamSpec **properties;

  GOrmDatabase *database = g_orm_context_get_database (context);

  if (!database){
    g_warning ("DATABASE NOT FOUND!");
    return;
  }

  if (!g_file_get_contents(file, &contents, NULL, error)) {
      return;
  }

  lines_array = g_ptr_array_new ();
  start = contents;
  p = contents;

  while (*p != '\0') {
      if (*p == '"') {
          inside_quotes = !inside_quotes; // Alterna se está dentro/fora de aspas
      } else if (*p == '\n' && !inside_quotes) {
          // Só quebra a linha se o \n NÃO estiver dentro de aspas!
          *p = '\0'; // Transforma o \n em fim de string temporariamente
          g_ptr_array_add (lines_array, g_strdup (start));
          start = p + 1;
      }
      p++;
  }

  // Adiciona a última linha se o arquivo não terminar com \n
  if (*start != '\0') {
      g_ptr_array_add (lines_array, g_strdup (start));
  }
  g_ptr_array_add (lines_array, NULL); // Finaliza o vetor com NULL igual ao g_strsplit

  // Converte o GPtrArray para o formato gchar** que seu código já usa
  lines = (gchar **) g_ptr_array_free (lines_array, FALSE);
  g_free (contents);

  total_linhas = g_strv_length(lines);
  if (total_linhas <= 1) {
    g_strfreev(lines);
    return;
  }

  if (!g_orm_database_transaction_open (database, error)){
    g_warning ("NO OPEN TRANSACTION");
    return;
  }

  // Pegamos a classe para listar as propriedades uma única vez antes do loop
  obj_class = g_type_class_ref (object_type);
  properties = g_object_class_list_properties (obj_class, &n_properties);

  for (int i = 0; lines[i] != NULL; i++) {
    GOrmModels *model;
    g_strchomp(lines[i]);
    if (lines[i][0] == '\0') continue;

    if (headers == NULL){
      headers = g_orm_import_get_headers(lines[i], ',');
      continue;
    }

    model = G_ORM_MODELS (g_object_new (object_type, NULL));

    for (guint x = 0; x < n_properties; x++)
    {
      GParamSpec *pspec = properties[x];
      g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);
      gchar *value;

      // Ignora metadados de controle interno do seu ORM
      if ((g_strcmp0 (prop_name,"table_name") == 0) || (g_strcmp0 (prop_name,"model_pk") == 0))
        continue;
      //if (forced && (g_strcmp0 (prop_name, g_orm_models_class_get_primary_key( (GOrmModelsClass *)obj_class ) ) == 0))
      //  continue;

      value = g_orm_import_get_value (lines[i], prop_name, headers, ',');

      // Preenche dinamicamente a propriedade mapeando o tipo correto
      g_orm_set_object_property_from_string (G_OBJECT(model), pspec, value);

      g_free (value);
    }

    g_orm_models_save (model, context);

    g_object_unref (model);
  }

  g_orm_database_transaction_commit (database, error);

  if (headers != NULL) {
    g_hash_table_destroy(headers);
  }

  g_free(properties);
  g_type_class_unref (obj_class); // Libera a referência da classe GType
  g_strfreev(lines);
}

void
g_orm_import (GType object_type, gchar *file, GOrmContext *context, GError **error)
{
  g_orm_import_forced_insert (object_type, file, FALSE, context, error);
}

/**
 * g_orm_export:
 * @object_type: the #GType of the #GOrmModels to be exported
 * @file: the path to the file where the data will be saved
 * @objects: (element-type GOrmModels): a list of #GOrmModels objects to export
 * @error: (nullable): return location for a #GError, or %NULL
 *
 * Exports a list of objects to a specific file.
 **/
void
g_orm_export (GType object_type, gchar *file, GPtrArray *objects, GError **error)
{
  GObjectClass *obj_class;
  guint n_properties;
  GParamSpec **properties;

  GString *csv_output;
  gboolean first_header = TRUE;

  g_return_if_fail (file != NULL);
  g_return_if_fail (objects != NULL);

  // 1. Reflete os metadados da estrutura a partir do GType
  obj_class = g_type_class_ref (object_type);
  properties = g_object_class_list_properties (obj_class, &n_properties);

  csv_output = g_string_new ("");

  // 2. CONSTRUÇÃO DO CABEÇALHO (Primeira Linha)
  for (guint x = 0; x < n_properties; x++) {
    GParamSpec *pspec = properties[x];
    g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);

    // Ignora metadados de controle interno do ORM
    if ((g_strcmp0 (prop_name, "table_name") == 0) || (g_strcmp0 (prop_name, "model_pk") == 0))
      continue;

    if (!first_header) {
      g_string_append_c (csv_output, ',');
    }
    g_string_append (csv_output, prop_name);
    first_header = FALSE;
  }
  g_string_append_c (csv_output, '\n');

  // 3. CONSTRUÇÃO DAS LINHAS DE DADOS
  for (guint i = 0; i < objects->len; i++) {
    GObject *obj = G_OBJECT (g_ptr_array_index (objects, i));
    gboolean first_column = TRUE;

    for (guint x = 0; x < n_properties; x++) {
      GParamSpec *pspec = properties[x];
      g_autofree gchar *prop_name = _g_param_spec_get_name_fixme_db (pspec);
      GValue gval = G_VALUE_INIT;
      gchar *csv_cell;

      if ((g_strcmp0 (prop_name, "table_name") == 0) || (g_strcmp0 (prop_name, "model_pk") == 0))
        continue;

      if (!first_column) {
        g_string_append_c (csv_output, ',');
      }

      // Extrai dinamicamente o valor do objeto via GValue
      g_value_init (&gval, G_PARAM_SPEC_VALUE_TYPE (pspec));
      g_object_get_property (obj, prop_name, &gval);

      // Converte o tipo do GValue para texto formatado para CSV
      csv_cell = g_orm_value_to_csv_string (&gval);
      g_string_append (csv_output, csv_cell);

      // Limpeza de memória da célula e do GValue temporário
      g_free (csv_cell);
      g_value_unset (&gval);

      first_column = FALSE;
    }
    g_string_append_c (csv_output, '\n');
  }

  // 4. GRAVAÇÃO NO ARQUIVO FÍSICO
  // Usamos g_file_set_contents que lida nativamente com erros de escrita e criação de arquivo
  if (!g_file_set_contents (file, csv_output->str, csv_output->len, error)) {
    g_warning ("Falha ao exportar arquivo para o caminho: %s", file);
  }

  // 5. LIMPEZA FINAL DA MEMÓRIA
  g_string_free (csv_output, TRUE);
  g_free (properties);
  g_type_class_unref (obj_class);
}


void
g_orm_export_with_query (GType object_type, gchar *file, GOrmQuery *query, GOrmContext *context, GError **error)
{
  GPtrArray *objects;

  g_return_if_fail (file != NULL);

  objects = g_orm_models_filter (object_type, query, error, context);
  if (!objects || (error && *error))
    return;
  g_orm_export (object_type, file, objects, error);
}

static gchar*
_g_param_spec_get_name_fixme_db (GParamSpec *pspec)
{
  const gchar* str = g_param_spec_get_name (pspec);
  gchar *tmp = g_strdup (str);
  g_strdelimit (tmp, "-", '_');
  return tmp;
}
