/* tools_ie_zip.c
 *
 * Copyright 2026 https://gitlab.com
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 */

#include "tools_ie_zip.h"

#include <glib/gi18n.h>
#include <gorm/tools/import_export.h>

#include <dirent.h>
#include <zip.h>
#include <glib/gstdio.h>

#include "../gui/import_export/bible-import-export.h"

#include "../models/models.h"

#include "../tools/xml-zefania.h"

#define ITEM_TYPE_MODEL_ROW (item_model_row_get_type ())
G_DECLARE_FINAL_TYPE (ItemModelRow, item_model_row, ITEM, MODEL_ROW, GObject)

struct _ItemModelRow
{
  GObject parent_instance;

  gboolean selecionar;
  gchar *modelo;
  gchar *modulo;
  gchar *status;
  gchar *status_text;
  gboolean overwrite;
  gboolean ignore_warnings;
  gboolean ignore_notes;

  GType bible_type;

  GObject *data;
};

G_DEFINE_TYPE (ItemModelRow, item_model_row, G_TYPE_OBJECT)

enum {
  PROP_SELECIONAR = 1,
  PROP_MODELO,
  PROP_MODULO,
  PROP_STATUS,
  PROP_STATUS_TEXT,
  PROP_DATA,
  PROP_OVERWRITE,
  PROP_IWARNINGS,
  PROP_INOTES,
  N_PROPERTIES
};

typedef struct {
  GListStore   *store;
  gchar        *name_file;
  GOrmContext  *context;
  gpointer      ui_window; // Ponteiro para a janela BibleImportExport
} ImportTaskData;

typedef struct {
  gpointer ui_window;
  double   fraction;
} ProgressInvokeData;

typedef struct {
  ItemModelRow *row;
  gchar        *status;
  gchar        *status_text;
} StatusInvokeData;

static gpointer tools_ie_backup_import_thread (gpointer data);

typedef struct {
  GListStore   *store;
  gchar        *name_file;
  GOrmContext  *context;
  gpointer      ui_window; // Ponteiro para a janela BibleImportExport
} ExportTaskData;

// Protótipo interno da função que rodará em Background
static gpointer tools_ie_backup_export_thread (gpointer data);

ItemModelRow* item_model_row_new (const gchar *modelo, const gchar *modulo, GType bible_type, const gchar* status);

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };

// Getters e Setters obrigatórios para o GObject realizar os Binds
static void
item_model_row_get_property (GObject *object, guint property_id, GValue *value, GParamSpec *pspec)
{
  ItemModelRow *self = ITEM_MODEL_ROW (object);
  switch (property_id) {
    case PROP_SELECIONAR: g_value_set_boolean (value, self->selecionar); break;
    case PROP_MODELO: g_value_set_string (value, self->modelo); break;
    case PROP_MODULO: g_value_set_string (value, self->modulo); break;
    case PROP_STATUS: g_value_set_string (value, self->status); break;
    case PROP_STATUS_TEXT: g_value_set_string (value, self->status_text); break;
    case PROP_DATA: g_value_set_object (value, self->data); break;
    case PROP_OVERWRITE: g_value_set_boolean (value, self->overwrite); break;
    case PROP_IWARNINGS: g_value_set_boolean (value, self->ignore_warnings); break;
    case PROP_INOTES: g_value_set_boolean (value, self->ignore_notes); break;
    default: G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec); break;
  }
}

static void
item_model_row_set_property (GObject *object, guint property_id, const GValue *value, GParamSpec *pspec)
{
  ItemModelRow *self = ITEM_MODEL_ROW (object);
  switch (property_id) {
    case PROP_SELECIONAR:
      self->selecionar = g_value_get_boolean (value);
      g_object_notify_by_pspec (object, obj_properties[PROP_SELECIONAR]);
      break;
    case PROP_MODELO:
      g_free (self->modelo); self->modelo = g_value_dup_string (value);
      break;
    case PROP_MODULO:
      g_free (self->modulo); self->modulo = g_value_dup_string (value);
      break;
    case PROP_STATUS_TEXT:
      g_free (self->status_text); self->status_text = g_value_dup_string (value);
      break;
    case PROP_STATUS:
      g_free (self->status); self->status = g_value_dup_string (value);
      // Notifica o GTK de que o status mudou para atualizar o GtkStack visualmente
      g_object_notify_by_pspec (object, obj_properties[PROP_STATUS]);
      break;
    case PROP_DATA:
      self->data = g_value_get_object (value);
      break;
    case PROP_OVERWRITE:
      self->overwrite = g_value_get_boolean (value);
      g_object_notify_by_pspec (object, obj_properties[PROP_OVERWRITE]);
      break;
    case PROP_IWARNINGS:
      self->ignore_warnings = g_value_get_boolean (value);
      g_object_notify_by_pspec (object, obj_properties[PROP_IWARNINGS]);
      break;
    case PROP_INOTES:
      self->ignore_notes = g_value_get_boolean (value);
      g_object_notify_by_pspec (object, obj_properties[PROP_INOTES]);
      break;
    default: G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec); break;
  }
}

static void
item_model_row_finalize (GObject *object)
{
  ItemModelRow *self = ITEM_MODEL_ROW (object);

  g_free (self->modelo);
  g_free (self->modulo);
  g_free (self->status);
  g_free (self->status_text);

  g_object_unref (self->data);

  G_OBJECT_CLASS (item_model_row_parent_class)->finalize (object);
}

static void
item_model_row_class_init (ItemModelRowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->get_property = item_model_row_get_property;
  object_class->set_property = item_model_row_set_property;
  object_class->finalize = item_model_row_finalize;

  // Registrando as propriedades no sistema de tipos do GObject
  obj_properties[PROP_SELECIONAR]  = g_param_spec_boolean ("selecionar", "Selecionar", "Selecionar item", FALSE, G_PARAM_READWRITE);
  obj_properties[PROP_MODELO]      = g_param_spec_string ("modelo", "Modelo", "Nome do modelo", NULL, G_PARAM_READWRITE);
  obj_properties[PROP_MODULO]      = g_param_spec_string ("modulo", "Modulo", "Nome do modulo", NULL, G_PARAM_READWRITE);
  obj_properties[PROP_STATUS_TEXT] = g_param_spec_string ("status-text", "Status Text", "Status Text", NULL, G_PARAM_READWRITE);
  obj_properties[PROP_STATUS]      = g_param_spec_string ("status", "Status", "Estado visual do stack", "text", G_PARAM_READWRITE);
  obj_properties[PROP_DATA]        = g_param_spec_object ("data", "data", "Data", G_TYPE_OBJECT, G_PARAM_READWRITE);
  obj_properties[PROP_OVERWRITE]   = g_param_spec_boolean ("overwrite", "Overwrite", "Overwrite Itens", TRUE, G_PARAM_READWRITE);
  obj_properties[PROP_IWARNINGS]   = g_param_spec_boolean ("ignore_warnings", "Ignore Warnings", "Force Ignore Warnings", FALSE, G_PARAM_READWRITE);
  obj_properties[PROP_INOTES]      = g_param_spec_boolean ("ignore_notes", "Ignore Notes", "Force Ignore Notes", FALSE, G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);
}

static void
item_model_row_init (ItemModelRow *self)
{
  self->data = NULL;
}

ItemModelRow*
item_model_row_new (const gchar *modelo, const gchar *modulo, GType bible_type, const gchar* status)
{
  ItemModelRow *row = g_object_new (ITEM_TYPE_MODEL_ROW, NULL);
  row->selecionar = TRUE;
  row->modelo = g_strdup (modelo);
  row->modulo = g_strdup (modulo);
  row->status_text = g_strdup (status);
  row->status = g_strdup ("text");
  row->overwrite = TRUE;
  row->bible_type = bible_type;
  return row;
}


static void
zip_add_path (zip_t *file_zip, const gchar *path_base, const gchar *sub_path);

void
g_rmdir_force (const gchar *caminho_pasta)
{
  DIR *dir = opendir (caminho_pasta);
  struct dirent *entrada;

  if (!dir)
    return;
  while ((entrada = readdir (dir)) != NULL)
  {
    g_autofree gchar *caminho_arquivo = NULL;
    if (strcmp (entrada->d_name, ".") == 0 || strcmp (entrada->d_name, "..") == 0)
      continue;

    caminho_arquivo = g_build_filename (caminho_pasta, entrada->d_name, NULL);
    if (g_file_test (caminho_arquivo, G_FILE_TEST_IS_DIR))
      g_rmdir_force (caminho_arquivo);
    else
      g_remove (caminho_arquivo); // Remove se for um arquivo individual
  }
  closedir (dir);
  g_rmdir (caminho_pasta); // Agora a pasta está vazia e pode ser removida
}

gboolean
tools_ie_import_forced_insert (GType object_type, gchar *dir, gboolean forced, GOrmContext *context, GError **error){
  gchar *nome_csv = g_strdup_printf ("%s.csv", g_type_name (object_type));
  gchar *caminho = g_build_filename (dir, nome_csv, NULL);

  g_orm_import_forced_insert (object_type, caminho, forced, context, error);

  g_free (nome_csv);
  g_free (caminho);

  if (error != NULL)
  {
    return FALSE;
  }
  return TRUE;
}

gboolean
tools_ie_import (GType object_type, gchar *dir, GOrmContext *context, GError **error)
{
  return tools_ie_import_forced_insert (object_type, dir, FALSE, context, error);
}

static gboolean
tools_ie_export (GType object_type,
                 gchar *dir, GOrmQuery *all,
                 GOrmContext *context, GError **error)
{
  gchar *nome_csv = g_strdup_printf ("%s.csv", g_type_name (object_type));
  gchar *caminho = g_build_filename (dir, nome_csv, NULL);

  g_orm_export_with_query (object_type, caminho, all, context, error);

  g_free (nome_csv);
  g_free (caminho);

  if (error != NULL)
  {
    return FALSE;
  }
  return TRUE;
}

gchar*
tools_ie_backup_get_dir (void)
{
  const gchar *user_data_dir = g_get_user_data_dir ();
  return g_build_filename (user_data_dir, "bible", "backup", NULL);
}

gboolean
tools_ie_backup_import (const gchar *name_file, GOrmContext *context, GError **error)
{
  g_autofree gchar *models_dir = NULL;
  g_autofree gchar *backup = tools_ie_backup_get_dir ();
  g_autofree gchar *bible_dir = g_build_filename (g_get_user_data_dir (), "bible", NULL);
  int erro = 0;

  zip_t *arquivo_zip;
  zip_int64_t num_arquivos;

  g_rmdir_force (backup);
  g_mkdir_with_parents (backup, 0755);
  g_mkdir_with_parents (bible_dir, 0755);

  // Abre o arquivo .zip para leitura
  arquivo_zip = zip_open (name_file, ZIP_RDONLY, &erro);
  if (!arquivo_zip)
    {
      g_warning ("Erro ao abrir o arquivo zip para importacao.");
      return FALSE;
    }

  // 3. Obtém o número total de arquivos dentro do pacote ZIP
  num_arquivos = zip_get_num_entries (arquivo_zip, 0);
  for (zip_int64_t i = 0; i < num_arquivos; i++)
    {
      zip_file_t *arquivo_interno;
      g_autofree gchar *caminho_extracao = NULL;
      g_autofree gchar *diretorio_pai = NULL;
      FILE *arquivo_destino;
      const char *nome_no_zip = zip_get_name (arquivo_zip, i, 0);
      if (!nome_no_zip)
        continue;

      // Ignorar barras de diretórios vazios mapeados explicitamente no ZIP
      if (nome_no_zip[strlen(nome_no_zip) - 1] == '/')
        continue;

      // FILTRO: Redireciona a extração baseado na pasta interna do ZIP
      if (g_str_has_prefix (nome_no_zip, "audiobook/"))
        {
          // Extrai direto para: user_data_dir/bible/audiobook/...
          caminho_extracao = g_build_filename (bible_dir, nome_no_zip, NULL);
        }
      else if (g_str_has_prefix (nome_no_zip, "static/"))
        {
          // Extrai direto para: user_data_dir/bible/static/...
          caminho_extracao = g_build_filename (bible_dir, nome_no_zip, NULL);
        }
      else if (g_str_has_prefix (nome_no_zip, "models/"))
        {
          // Extrai temporariamente para: user_data_dir/bible/backup/models/...
          caminho_extracao = g_build_filename (backup, nome_no_zip, NULL);
        }
      else
        {
          // Ignora qualquer outra pasta ou arquivo solto no ZIP que não nos interesse
          continue;
        }

      // Abre o arquivo de origem diretamente do fluxo do ZIP
      arquivo_interno = zip_fopen_index (arquivo_zip, i, 0);
      if (!arquivo_interno)
        continue;

      // CORREÇÃO CRÍTICA: Garante que as subpastas no disco existam antes do fopen
      diretorio_pai = g_path_get_dirname (caminho_extracao);
      g_mkdir_with_parents (diretorio_pai, 0755);

      arquivo_destino = fopen (caminho_extracao, "wb");
      if (arquivo_destino)
      {
        char buffer[4096];
        zip_int64_t bytes_lidos;

        // Escreve os dados do ZIP para o arquivo no disco rígido
        while ((bytes_lidos = zip_fread (arquivo_interno, buffer, sizeof(buffer))) > 0)
          {
            fwrite (buffer, 1, bytes_lidos, arquivo_destino);
          }
        fclose (arquivo_destino);
      }

      zip_fclose (arquivo_interno);
    }

  // Fecha o arquivo ZIP, liberando o ponteiro
  zip_close (arquivo_zip);

  // Define o caminho correto onde os CSVs da pasta 'models' foram extraídos
  models_dir = g_build_filename (backup, "models", NULL);

  // Importação do modelo BIBLE_TYPE_VERSION
  tools_ie_import (BIBLE_TYPE_VERSION, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar Versions da Biblia: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo BIBLE_TYPE_BOOK
  tools_ie_import (BIBLE_TYPE_BOOK, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar livros da Biblia: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo BIBLE_TYPE_REFS
  tools_ie_import (BIBLE_TYPE_REFS, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar Referencias da Biblia: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo BIBLE_TYPE_VERSE
  tools_ie_import (BIBLE_TYPE_VERSE, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar Versiculos da Biblia: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo BIBLE_TYPE_PROMISES
  tools_ie_import (BIBLE_TYPE_PROMISES, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar promessas: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo BIBLE_TYPE_AUTHOR_NOTE
  tools_ie_import (BIBLE_TYPE_AUTHOR_NOTE, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar Authors: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo BIBLE_TYPE_NOTE
  tools_ie_import (BIBLE_TYPE_NOTE, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar Notes: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo QUIZ_TYPE_MEDAL
  tools_ie_import (QUIZ_TYPE_MEDAL, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar Quiz Medals: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo QUIZ_TYPE_QUESTION
  tools_ie_import (QUIZ_TYPE_QUESTION, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar Quiz Questions: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // Importação do modelo QUIZ_TYPE_OPTION
  tools_ie_import (QUIZ_TYPE_OPTION, models_dir, context, error);

  if (error && *error != NULL)
  {
    g_warning ("Erro ao importar Quiz Options: %s", ((GError*)*error)->message);
    g_clear_error (error);
//    return FALSE;
  }

  // 5. Limpeza pós-execução: Remove os arquivos gerados temporariamente para não ocupar espaço
  g_rmdir_force (backup);

  g_print ("Backup importado com sucesso!\n");
  return TRUE;
}

static gboolean
tools_ie_backup_export_models (GOrmContext *context)
{
  g_autofree gchar *models_dir = NULL;
  g_autofree gchar *backup = tools_ie_backup_get_dir ();
  GError *error = NULL;
  g_autoptr(GOrmQuery) all = g_orm_query_new ();

  models_dir = g_build_filename (backup, "models", NULL);

  // Correção: Esvazia e remove a pasta antiga de forma segura
  g_rmdir_force (backup);
  g_mkdir_with_parents (models_dir, 0755);

  /* INICIALIZAR A EXPORTAÇÃO DAS TABELAS */

  /* ========================================================================= */
  /*                      EXPORTAÇÃO DOS MODELOS DA BÍBLIA                     */
  /* ========================================================================= */

  // 1. Versões da Bíblia
  tools_ie_export (BIBLE_TYPE_VERSION, models_dir, all, context, &error);
  if (error != NULL) {
    g_warning ("Erro ao exportar Versions: %s", error->message);
    g_clear_error (&error);
    return FALSE;
  }

  tools_ie_export (BIBLE_TYPE_BOOK, models_dir, all, context, &error);

  if (error != NULL){
    g_clear_error (&error);
    return FALSE;
  }

  tools_ie_export (BIBLE_TYPE_REFS, models_dir, all, context, &error);

  if (error != NULL){
    g_clear_error (&error);
    return FALSE;
  }

  tools_ie_export (BIBLE_TYPE_VERSE, models_dir, all, context, &error);

  if (error != NULL){
    g_clear_error (&error);
    return FALSE;
  }

  tools_ie_export (BIBLE_TYPE_PROMISES, models_dir, all, context, &error);

  if (error != NULL){
    g_clear_error (&error);
    return FALSE;
  }

  // 6. Autor das Notas
  tools_ie_export (BIBLE_TYPE_AUTHOR_NOTE, models_dir, all, context, &error);
  if (error != NULL) {
    g_warning ("Erro ao exportar Authors: %s", error->message);
    g_clear_error (&error);
    return FALSE;
  }

  // 7. Notas Gerais / Pessoais
  tools_ie_export (BIBLE_TYPE_NOTE, models_dir, all, context, &error);
  if (error != NULL) {
    g_warning ("Erro ao exportar Notes: %s", error->message);
    g_clear_error (&error);
    return FALSE;
  }

  /* ========================================================================= */
  /*                       EXPORTAÇÃO DOS MODELOS DO QUIZ                      */
  /* ========================================================================= */

  // 1. Medalhas conquistadas no Quiz
  tools_ie_export (QUIZ_TYPE_MEDAL, models_dir, all, context, &error);
  if (error != NULL) {
    g_warning ("Erro ao exportar Quiz Medals: %s", error->message);
    g_clear_error (&error);
    return FALSE;
  }

  // 2. Perguntas do Quiz
  tools_ie_export (QUIZ_TYPE_QUESTION, models_dir, all, context, &error);
  if (error != NULL) {
    g_warning ("Erro ao exportar Quiz Questions: %s", error->message);
    g_clear_error (&error);
    return FALSE;
  }

  // 3. Opções/Respostas das perguntas
  tools_ie_export (QUIZ_TYPE_OPTION, models_dir, all, context, &error);
  if (error != NULL) {
    g_warning ("Erro ao exportar Quiz Options: %s", error->message);
    g_clear_error (&error);
    return FALSE;
  }

  /* FINALIZAR A EXPORTAÇÃO DAS TABELAS */

  return TRUE;
}

gboolean
tools_ie_backup_export (const gchar *name_file, GOrmContext *context, GError **error)
{
  g_autofree gchar *backup = tools_ie_backup_get_dir ();
  // Caminho base onde a pasta "audiobook" e a pasta "backup" residem (user_data_dir/bible)
  g_autofree gchar *bible_dir = g_build_filename (g_get_user_data_dir (), "bible", NULL);

  int erro = 0;
  zip_t *arquivo_zip;

  // 1. Executa a exportação das tabelas SQL para arquivos CSV dentro de backup/models
  if (!tools_ie_backup_export_models (context)){
    return FALSE;
  }

  // 2. Cria ou abre o arquivo .zip para escrita
  arquivo_zip = zip_open (name_file, ZIP_CREATE | ZIP_TRUNCATE, &erro);
  if (!arquivo_zip){
    g_warning ("Erro ao criar o arquivo zip.");
    return FALSE;
  }

  // 3. Adiciona a pasta temporária "backup/models/" para dentro do ZIP
  // Passamos o caminho absoluto até 'backup' e começamos varrendo a partir da raiz dele
  zip_add_path (arquivo_zip, backup, "");

  // 4. Adiciona a pasta de áudios física "bible/audiobook/" para dentro do ZIP
  // Como queremos que ela entre no zip mantendo o nome "audiobook/…", passamos 'bible_dir' como base e 'audiobook' como sub_caminho
  zip_add_path (arquivo_zip, bible_dir, "audiobook");

  // 4. Adiciona a pasta de áudios física "bible/static/" para dentro do ZIP
  zip_add_path (arquivo_zip, bible_dir, "static");

  // 5. Finaliza e grava o arquivo .zip no disco físico
  zip_close (arquivo_zip);
  g_print ("Backup compactado com sucesso em '%s'!\n", name_file);

  // 6. Limpeza pós-execução: Remove os CSVs temporários criados em backup
  g_rmdir_force (backup);

  return TRUE;
}

static void
zip_add_path (zip_t *file_zip, const gchar *path_base, const gchar *sub_path)
{
  g_autofree gchar *caminho_completo = g_build_filename (path_base, sub_path, NULL);
  GError *erro_dir = NULL;
  GDir *dir = g_dir_open (caminho_completo, 0, &erro_dir);

  const gchar *nome_entrada;

  if (!dir){
    if (erro_dir)
      g_clear_error (&erro_dir);
    return;
  }
  while ((nome_entrada = g_dir_read_name (dir)) != NULL){
    g_autofree gchar *caminho_fisico = NULL;
    // Constrói o caminho relativo que o arquivo terá DENTRO do arquivo ZIP
    g_autofree gchar *caminho_relativo_zip = NULL;
    if (sub_path && strlen(sub_path) > 0)
      caminho_relativo_zip = g_build_filename (sub_path, nome_entrada, NULL);
    else
      caminho_relativo_zip = g_strdup (nome_entrada);

    caminho_fisico = g_build_filename (path_base, caminho_relativo_zip, NULL);

    // Se for um diretório, chama a função recursivamente
    if (g_file_test (caminho_fisico, G_FILE_TEST_IS_DIR)){
      zip_add_path (file_zip, path_base, caminho_relativo_zip);
    } else {
      // Se for um arquivo, cria a fonte e adiciona ao ZIP
      zip_source_t *fonte = zip_source_file (file_zip, caminho_fisico, 0, 0);
      if (fonte) {
        // O zip_file_add usa o caminho relativo para recriar a estrutura de pastas no ZIP
        if (zip_file_add (file_zip, caminho_relativo_zip, fonte, ZIP_FL_OVERWRITE) < 0){
          g_warning ("Falha ao adicionar o arquivo ao zip: %s", caminho_relativo_zip);
          zip_source_free (fonte);
        }
      }
    }
  }

  g_dir_close (dir);
}

GListStore *
tools_ie_backup_reorder(GListStore *store)
{
  GListStore *store_reorder;
  guint n_itens;

  int sequencia_tipos[] = {
    BIBLE_TYPE_VERSION,
    BIBLE_TYPE_BOOK,
    BIBLE_TYPE_VERSE,
    BIBLE_TYPE_REFS,
    BIBLE_TYPE_PROMISES,
    BIBLE_TYPE_TAG,
    BIBLE_TYPE_AUTHOR_NOTE,
    BIBLE_TYPE_NOTE,
    BIBLE_TYPE_DICTIONARY,
    BIBLE_TYPE_EVENT_CATEGORY,
    BIBLE_TYPE_PERIOD_CATEGORY,
    BIBLE_TYPE_PERIOD,
    BIBLE_TYPE_EVENT,
    BIBLE_TYPE_PERSON,
    BIBLE_TYPE_EVENT_PERSON,
    BIBLE_TYPE_PERSON_FUNCTION,
    QUIZ_TYPE_MEDAL,
    QUIZ_TYPE_QUESTION,
    QUIZ_TYPE_OPTION,
    ZEFANIA_TYPE_FILE,
    G_TYPE_NONE
  };

  guint total_tipos = sizeof(sequencia_tipos) / sizeof(sequencia_tipos[0]);

  if (!store || !G_IS_LIST_MODEL(store)) return NULL;

  store_reorder = g_list_store_new (ITEM_TYPE_MODEL_ROW);
  n_itens = g_list_model_get_n_items(G_LIST_MODEL(store));

  // 1. Percorre cada tipo na ordem de dependência exigida
  for (guint t = 0; t < total_tipos; t++) {
    int tipo_atual = sequencia_tipos[t];

    // 2. Procura na lista original por itens que correspondam ao tipo atual
    for (guint i = 0; i < n_itens; i++) {
      ItemModelRow *item = g_list_model_get_item(G_LIST_MODEL(store), i);
      if (!item) continue;

      if (((int)item->bible_type) == tipo_atual) {
        // g_list_store_append incrementa a referência do item internamente
        g_list_store_append (store_reorder, item);
      }

      // Obrigatoriamente liberamos a referência gerada pelo g_list_model_get_item
      g_object_unref(item);
    }
  }

  g_object_unref (store);

  return store_reorder;
}


GListStore *
tools_ie_backup_preload_export (const gchar *name_file, GError **error)
{
  GListStore *lista_tabela = g_list_store_new (ITEM_TYPE_MODEL_ROW);

  ItemModelRow *row;

  row = item_model_row_new (_("Versions"), "Bible", BIBLE_TYPE_VERSION, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Books of the Bible"), "Bible", BIBLE_TYPE_BOOK, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("References"), "Bible", BIBLE_TYPE_REFS, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Verses"), "Bible", BIBLE_TYPE_VERSE, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Promises"), "Bible", BIBLE_TYPE_PROMISES, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("TAGs"), "Bible", BIBLE_TYPE_TAG, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Users / Authors"), "Base", BIBLE_TYPE_AUTHOR_NOTE, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Notes"), "Annotation", BIBLE_TYPE_NOTE, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Dictionary"), "Dictionary", BIBLE_TYPE_DICTIONARY, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Medals"), "Quiz", QUIZ_TYPE_MEDAL, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Questions"), "Quiz", QUIZ_TYPE_QUESTION, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new (_("Options"), "Quiz", QUIZ_TYPE_OPTION, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new ("STATIC", "Base", G_TYPE_NONE, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  row = item_model_row_new ("AUDIOBOOK", "Audio Book", G_TYPE_NONE, _("Waiting…"));
  g_list_store_append (lista_tabela, row);
  g_object_unref (row);

  return lista_tabela;
}

// O GListStore armazenará os objetos ItemModelRow e atualizará a UI automaticamente
GListStore *
tools_ie_backup_preload_import (const gchar *name_file, GError **error)
{
  g_autofree gchar *backup = tools_ie_backup_get_dir ();
  g_autofree gchar *bible_dir = g_build_filename (g_get_user_data_dir (), "bible", NULL);
  g_autoptr(ItemModelRow) static_r = NULL;
  g_autoptr(ItemModelRow) audiobook_r = NULL;
  int erro = 0;

  gboolean audiobook = FALSE;
  gboolean staticr = FALSE;


  // Cria a lista onde os itens que o usuário verá serão guardados
  GListStore *lista_tabela = g_list_store_new (ITEM_TYPE_MODEL_ROW);

  zip_t *arquivo_zip = zip_open (name_file, ZIP_RDONLY, &erro);
  zip_int64_t num_arquivos;
  if (!arquivo_zip) {
    g_warning ("Erro ao abrir o arquivo zip para pre-carregamento.");
    return NULL;
  }

  g_rmdir_force (backup);
  g_mkdir_with_parents (backup, 0755);
  g_mkdir_with_parents (bible_dir, 0755);

  num_arquivos = zip_get_num_entries (arquivo_zip, 0);

  for (zip_int64_t i = 0; i < num_arquivos; i++)
  {
    zip_file_t *arquivo_interno;
    FILE *arquivo_destino;
    g_autofree gchar *caminho_extracao = NULL;
    g_autofree gchar *diretorio_pai = NULL;
    const char *nome_no_zip = zip_get_name (arquivo_zip, i, 0);
    if (!nome_no_zip || nome_no_zip[strlen(nome_no_zip) - 1] == '/')
      continue;

    if (g_str_has_prefix (nome_no_zip, "audiobook/") ) {
      // caminho_extracao = g_build_filename (bible_dir, nome_no_zip, NULL);

      if (!audiobook){
        audiobook_r = item_model_row_new ("AUDIOBOOK", "Audio Book", G_TYPE_NONE, _("Waiting…"));
        g_list_store_append (lista_tabela, audiobook_r);
        audiobook=TRUE;
      }
      continue;
    }
    else if (g_str_has_prefix (nome_no_zip, "static/")) {
      // caminho_extracao = g_build_filename (bible_dir, nome_no_zip, NULL);

      if (!staticr){
        static_r = item_model_row_new ("STATIC", "Base", G_TYPE_NONE, _("Waiting…"));
        g_list_store_append (lista_tabela, static_r);
        staticr = TRUE;
      }
      continue;
    }
    else if (g_str_has_prefix (nome_no_zip, "schemas/")) {
      g_autoptr(ItemModelRow) row = NULL;
      // Extrai temporariamente para: user_data_dir/bible/backup/schemas/…
      caminho_extracao = g_build_filename (backup, nome_no_zip, NULL);

      row = item_model_row_new ("SCHEMAS", caminho_extracao, ZEFANIA_TYPE_FILE, _("Waiting…"));
      g_list_store_append (lista_tabela, row);

      row->data = G_OBJECT(zefania_file_new (row->modulo));

      // if (row->data==NULL ){}
    }
    else if (g_str_has_prefix (nome_no_zip, "models/")) {
      // Extrai temporariamente para: user_data_dir/bible/backup/models/…
      caminho_extracao = g_build_filename (backup, nome_no_zip, NULL);

      // Mapeia quais modelos estão presentes analisando o nome do arquivo interno
      if (g_strrstr (nome_no_zip, "Version")){
        ItemModelRow *row = item_model_row_new (_("Versions"), "Bible", BIBLE_TYPE_VERSION, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
        g_object_unref (row);
      }
      if (g_strrstr (nome_no_zip, "Book")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Books of the Bible"), "Bible", BIBLE_TYPE_BOOK, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Refs")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("References"), "Bible", BIBLE_TYPE_REFS, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Verse")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Verses"), "Bible", BIBLE_TYPE_VERSE, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Promises")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Promises"), "Bible", BIBLE_TYPE_PROMISES, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Tag")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("TAGs"), "Bible", BIBLE_TYPE_TAG, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "AuthorNote")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Users / Authors"), "Base", BIBLE_TYPE_AUTHOR_NOTE, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Note") && !g_strrstr (nome_no_zip, "AuthorNote")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Notes"), "Annotation", BIBLE_TYPE_NOTE, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Dictionary")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Dictionary"), "Dictionary", BIBLE_TYPE_DICTIONARY, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "PeriodCategory")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Period Category"), "Timeline", BIBLE_TYPE_PERIOD_CATEGORY, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Period.csv")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Period"), "Timeline", BIBLE_TYPE_PERIOD, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Event.csv")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Event"), "Timeline", BIBLE_TYPE_EVENT, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "EventCategory")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Event Category"), "Timeline", BIBLE_TYPE_EVENT_CATEGORY, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "EventPerson")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Event Person"), "Timeline", BIBLE_TYPE_EVENT_PERSON, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Person.csv") && !g_strrstr (nome_no_zip, "EventPerson")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Person"), "Timeline", BIBLE_TYPE_PERSON, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "PersonFunction")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Person Functions"), "Timeline", BIBLE_TYPE_PERSON_FUNCTION, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Medal")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Medals"), "Quiz", QUIZ_TYPE_MEDAL, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Question")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Questions"), "Quiz", QUIZ_TYPE_QUESTION, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
      if (g_strrstr (nome_no_zip, "Option")){
        g_autoptr(ItemModelRow) row = item_model_row_new (_("Options"), "Quiz", QUIZ_TYPE_OPTION, _("Waiting…"));
        g_list_store_append (lista_tabela, row);
      }
    }
    else {
      continue;
    }

    arquivo_interno = zip_fopen_index (arquivo_zip, i, 0);
    if (!arquivo_interno) continue;

    diretorio_pai = g_path_get_dirname (caminho_extracao);
    g_mkdir_with_parents (diretorio_pai, 0755);

    arquivo_destino = fopen (caminho_extracao, "wb");
    if (arquivo_destino) {
      char buffer[4096];
      zip_int64_t bytes_lidos;
      while ((bytes_lidos = zip_fread (arquivo_interno, buffer, sizeof(buffer))) > 0) {
        fwrite (buffer, 1, bytes_lidos, arquivo_destino);
      }
      fclose (arquivo_destino);
    }
    zip_fclose (arquivo_interno);

  }
  zip_close (arquivo_zip);

  return tools_ie_backup_reorder(lista_tabela);
}


// ----------------------------------------------------------------- //
/* IMPORT */
// ----------------------------------------------------------------- //

static gboolean
invoke_update_progress_cb (gpointer user_data)
{
  ProgressInvokeData *pdata = (ProgressInvokeData *)user_data;
  // Aciona a barra de progresso na thread principal através do método público

  bible_import_export_update_progress (pdata->ui_window, pdata->fraction);

  g_free (pdata);

  while (g_main_context_pending (NULL)) g_main_context_iteration (NULL, FALSE);

  return G_SOURCE_REMOVE;
}

// Função para postar o progresso com segurança entre threads
static void
post_progress_to_main_thread (gpointer ui_window, double fraction)
{
  ProgressInvokeData *pdata = g_new0 (ProgressInvokeData, 1);
  pdata->ui_window = ui_window;
  pdata->fraction = fraction;
  g_main_context_invoke (NULL, invoke_update_progress_cb, pdata);
}

static gboolean
invoke_update_status_cb (gpointer user_data)
{
  StatusInvokeData *sdata = (StatusInvokeData *)user_data;
  if (sdata->status)
    g_object_set (sdata->row, "status", sdata->status, NULL);
  if (sdata->status_text)
    g_object_set (sdata->row, "status-text", sdata->status_text, NULL);

  g_object_unref (sdata->row);
  g_free (sdata->status);
  g_free (sdata->status_text);
  g_free (sdata);
  return G_SOURCE_REMOVE;
}

static void
post_status_to_main_thread (ItemModelRow *row, const gchar *status, const gchar *status_text)
{
  StatusInvokeData *sdata = g_new0 (StatusInvokeData, 1);
  sdata->row = g_object_ref (row);
  sdata->status = g_strdup (status);
  sdata->status_text = g_strdup (status_text);
  g_main_context_invoke (NULL, invoke_update_status_cb, sdata);
}

// Estrutura para sinalizar o término total do processo
static gboolean
invoke_import_finished_cb (gpointer user_data)
{
  BibleImportExport *ui = BIBLE_IMPORT_EXPORT (user_data);
  bible_import_export_set_loading (ui, FALSE);
  bible_import_export_show_notification (ui, _("Import completed successfully!"));
  return G_SOURCE_REMOVE;
}

static void
tools_ie_backup_import_zefania (ItemModelRow *row, GOrmContext *context, GError **error)
{
  ZefaniaFile *zfile = ZEFANIA_FILE(row->data);

  GOrmDatabase *database = g_orm_context_get_database (context);

  gboolean transaction_active = FALSE;

  if (g_orm_database_transaction_open (database, error)) {
    transaction_active = TRUE;
  }

  // IMPORT ZEFANIA FILE
  if (zefania_file_open (ZEFANIA_FILE (zfile), error)){
    GPtrArray *books;
    const gchar *v_code = NULL;
    g_autoptr(AuthorNote) author = NULL;
    Version *version = zefania_file_get_version (zfile, FALSE);

    if (version != NULL) {
      g_autoptr(Version) db_version = NULL;
      v_code = bible_version_get_code (version);

      // Tratamento do Overwrite para a Versão da Bíblia
      if (row->overwrite) {
        db_version = bible_version_new_by_code (v_code, context, error);
        if (db_version)
          bible_version_set_id (version, bible_version_get_id (db_version));
        //g_message ("Salvando - overwrite Version");
      }

      //g_message ("Salvando Version");
      g_orm_models_save (G_ORM_MODELS (version), context);
      db_version = bible_version_new_by_code (v_code, context, error);
      bible_version_set_id (version, bible_version_get_id (db_version));
    }

    // SAVE BOOKs
    books = zefania_file_load_bible_books (zfile, bible_version_get_locale(version) );

    if (books != NULL) {
      // Se overwrite estiver ativo, removemos livros anteriores do mesmo locale para evitar conflitos
      if (row->overwrite && books->len > 0) {
        g_autoptr(GOrmQuery) b_query = g_orm_query_new ();
        GValue locale_val = G_VALUE_INIT;

        g_value_init (&locale_val, G_TYPE_STRING);
        g_value_set_string (&locale_val, bible_version_get_locale (version));
        b_query = g_orm_query_filter (b_query, "locale", "=", &locale_val, NULL);

        // Remove em lote os registros antigos condizentes com o locale
        g_orm_models_delete_with_query (BIBLE_TYPE_BOOK, b_query, error, context);
        g_value_unset (&locale_val);
      }

      // Itera salvando cada livro
      for (guint i2 = 0; i2 < books->len; i2++) {
        Book *b = BIBLE_BOOK (g_ptr_array_index (books, i2));
        g_orm_models_save (G_ORM_MODELS (b), context);
      }
      g_ptr_array_unref (books);
      //g_message ("Salvando Livros");
    }

    // PROCESSA AS NOTAS DE AUTOR ( SE NÃO ESTIVEREM IGNORADAS )
    if (!row->ignore_notes){
      // Procura por AuthorNote existente se overwrite estiver ativo
      if (row->overwrite){
        author = bible_author_note_new_by_uid (v_code, context, error);

        if (!author) {
          author = bible_author_note_new ();
        }
      }else{
        author = bible_author_note_new ();
      }

      zefania_file_populate_author (zfile, author);
      g_orm_models_save (G_ORM_MODELS (author), context);
      //g_message ("Salvando Autor");
    } else {
      author = NULL;
    }

    //g_message ("Salvando Versiculos e Notas...");
    // SALVAMOS OS VERSICULOS
    zefania_file_save_bible_verses (zfile, author, row->overwrite, FALSE, context, error);

    zefania_file_close (zfile);

    if (transaction_active){
      g_orm_database_transaction_commit (database, error);
      if (error && *error!=NULL) {
        transaction_active = FALSE;
        g_printerr ("Erro ao commitar transação, aplicando rollback...\n");
        g_orm_database_transaction_rollback (database, NULL);
      }
    }
  } else {
    if (transaction_active){
      g_orm_database_transaction_rollback (database, NULL);
    }
  }
}

static void
tools_ie_backup_import_static (const gchar *name_file, GError **error)
{
  g_autofree gchar *models_dir = NULL;
  g_autofree gchar *backup = tools_ie_backup_get_dir ();
  g_autofree gchar *bible_dir = g_build_filename (g_get_user_data_dir (), "bible", NULL);
  int erro = 0;

  zip_t *arquivo_zip;
  zip_int64_t num_arquivos;

  g_rmdir_force (backup);
  g_mkdir_with_parents (backup, 0755);
  g_mkdir_with_parents (bible_dir, 0755);

  // Abre o arquivo .zip para leitura
  arquivo_zip = zip_open (name_file, ZIP_RDONLY, &erro);
  if (!arquivo_zip)
  {
    g_warning ("Erro ao abrir o arquivo zip para importacao.");
    return;
  }

  // 3. Obtém o número total de arquivos dentro do pacote ZIP
  num_arquivos = zip_get_num_entries (arquivo_zip, 0);
  for (zip_int64_t i = 0; i < num_arquivos; i++)
    {
      zip_file_t *arquivo_interno;
      FILE *arquivo_destino;
      g_autofree gchar *caminho_extracao = NULL;
      g_autofree gchar *diretorio_pai = NULL;
      const char *nome_no_zip = zip_get_name (arquivo_zip, i, 0);
      if (!nome_no_zip)
        continue;

      // Ignorar barras de diretórios vazios mapeados explicitamente no ZIP
      if (nome_no_zip[strlen(nome_no_zip) - 1] == '/')
        continue;

      // FILTRO: Redireciona a extração baseado na pasta interna do ZIP
      if (g_str_has_prefix (nome_no_zip, "static/"))
        {
          // Extrai direto para: user_data_dir/bible/static/...
          caminho_extracao = g_build_filename (bible_dir, nome_no_zip, NULL);
        }
      //else if (g_str_has_prefix (nome_no_zip, "models/"))
      //  {
      //    // Extrai temporariamente para: user_data_dir/bible/backup/models/...
      //    caminho_extracao = g_build_filename (backup, nome_no_zip, NULL);
      //  }
      else
        {
          // Ignora qualquer outra pasta ou arquivo solto no ZIP que não nos interesse
          continue;
        }

      // Abre o arquivo de origem diretamente do fluxo do ZIP
      arquivo_interno = zip_fopen_index (arquivo_zip, i, 0);
      if (!arquivo_interno)
        continue;

      // CORREÇÃO CRÍTICA: Garante que as subpastas no disco existam antes do fopen
      diretorio_pai = g_path_get_dirname (caminho_extracao);
      g_mkdir_with_parents (diretorio_pai, 0755);

      arquivo_destino = fopen (caminho_extracao, "wb");
      if (arquivo_destino)
      {
        char buffer[4096];
        zip_int64_t bytes_lidos;

        // Escreve os dados do ZIP para o arquivo no disco rígido
        while ((bytes_lidos = zip_fread (arquivo_interno, buffer, sizeof(buffer))) > 0)
          {
            fwrite (buffer, 1, bytes_lidos, arquivo_destino);
          }
        fclose (arquivo_destino);
      }

      zip_fclose (arquivo_interno);
    }

  // Fecha o arquivo ZIP, liberando o ponteiro
  zip_close (arquivo_zip);

  // 5. Limpeza pós-execução: Remove os arquivos gerados temporariamente para não ocupar espaço
  //g_rmdir_force (backup);

  //g_print ("Backup importado com sucesso!\n");
}

static void
tools_ie_backup_import_audiobook (const gchar *name_file, GError **error)
{
  g_autofree gchar *models_dir = NULL;
  g_autofree gchar *backup = tools_ie_backup_get_dir ();
  g_autofree gchar *bible_dir = g_build_filename (g_get_user_data_dir (), "bible", NULL);
  int erro = 0;

  zip_t *arquivo_zip;
  zip_int64_t num_arquivos;

  g_rmdir_force (backup);
  g_mkdir_with_parents (backup, 0755);
  g_mkdir_with_parents (bible_dir, 0755);

  // Abre o arquivo .zip para leitura
  arquivo_zip = zip_open (name_file, ZIP_RDONLY, &erro);
  if (!arquivo_zip)
  {
    g_warning ("Erro ao abrir o arquivo zip para importacao.");
    return;
  }

  // 3. Obtém o número total de arquivos dentro do pacote ZIP
  num_arquivos = zip_get_num_entries (arquivo_zip, 0);
  for (zip_int64_t i = 0; i < num_arquivos; i++)
    {
      zip_file_t *arquivo_interno;
      FILE *arquivo_destino;
      g_autofree gchar *caminho_extracao = NULL;
      g_autofree gchar *diretorio_pai = NULL;
      const char *nome_no_zip = zip_get_name (arquivo_zip, i, 0);
      if (!nome_no_zip)
        continue;

      // Ignorar barras de diretórios vazios mapeados explicitamente no ZIP
      if (nome_no_zip[strlen(nome_no_zip) - 1] == '/')
        continue;

      // FILTRO: Redireciona a extração baseado na pasta interna do ZIP
      if (g_str_has_prefix (nome_no_zip, "audiobook/"))
        {
          // Extrai direto para: user_data_dir/bible/audiobook/...
          caminho_extracao = g_build_filename (bible_dir, nome_no_zip, NULL);
        }
      //else if (g_str_has_prefix (nome_no_zip, "models/"))
      //  {
      //    // Extrai temporariamente para: user_data_dir/bible/backup/models/...
      //    caminho_extracao = g_build_filename (backup, nome_no_zip, NULL);
      //  }
      else
        {
          // Ignora qualquer outra pasta ou arquivo solto no ZIP que não nos interesse
          continue;
        }

      // Abre o arquivo de origem diretamente do fluxo do ZIP
      arquivo_interno = zip_fopen_index (arquivo_zip, i, 0);
      if (!arquivo_interno)
        continue;

      // CORREÇÃO CRÍTICA: Garante que as subpastas no disco existam antes do fopen
      diretorio_pai = g_path_get_dirname (caminho_extracao);
      g_mkdir_with_parents (diretorio_pai, 0755);

      arquivo_destino = fopen (caminho_extracao, "wb");
      if (arquivo_destino)
      {
        char buffer[4096];
        zip_int64_t bytes_lidos;

        // Escreve os dados do ZIP para o arquivo no disco rígido
        while ((bytes_lidos = zip_fread (arquivo_interno, buffer, sizeof(buffer))) > 0)
          {
            fwrite (buffer, 1, bytes_lidos, arquivo_destino);
          }
        fclose (arquivo_destino);
      }

      zip_fclose (arquivo_interno);
    }

  // Fecha o arquivo ZIP, liberando o ponteiro
  zip_close (arquivo_zip);

  // 5. Limpeza pós-execução: Remove os arquivos gerados temporariamente para não ocupar espaço
  //g_rmdir_force (backup);

  //g_print ("Backup importado com sucesso!\n");
}

static gpointer
tools_ie_backup_import_thread (gpointer data)
{
  ImportTaskData *tdata = (ImportTaskData *)data;
  GError *error = NULL;

  g_autofree gchar *backup = tools_ie_backup_get_dir ();
  g_autofree gchar *models_dir = g_build_filename (backup, "models", NULL);

  guint n_itens = g_list_model_get_n_items (G_LIST_MODEL (tdata->store));

  for (guint i = 0; i < n_itens; i++)
  {
    g_autoptr(ItemModelRow) row = ITEM_MODEL_ROW (g_list_model_get_item (G_LIST_MODEL (tdata->store), i));

    if (row->selecionar)
    {
      double fraction;

      // 1. Notifica a UI para ativar o spinner na linha específica via contexto assíncrono
      post_status_to_main_thread (row, "spinner", NULL);

      // Calculo da fração de progresso
      fraction = (double)(i + 1) / (double)(n_itens*2);
      post_progress_to_main_thread (tdata->ui_window, fraction);

      // 2. Executa o processamento em lote pesado (Não trava mais a interface)
      if (row->bible_type == ZEFANIA_TYPE_FILE) {
        tools_ie_backup_import_zefania (row, tdata->context, &error);
      } else if (row->bible_type == G_TYPE_NONE) {
        if (g_strcmp0 (row->modelo, "STATIC") == 0)
          tools_ie_backup_import_static (tdata->name_file, &error);
        else if (g_strcmp0 (row->modelo, "AUDIOBOOK") == 0)
          tools_ie_backup_import_audiobook (tdata->name_file, &error);

        if (error) g_clear_error(&error);
      } else {
        tools_ie_import (row->bible_type, models_dir, tdata->context, &error);
        if (error) g_clear_error(&error);
      }

      // 3. Modifica o status final da linha para Sucesso com segurança
      post_status_to_main_thread (row, "text", "✅");
      post_progress_to_main_thread (tdata->ui_window, fraction*2);
    }
  }

  // Preenche 100% ao finalizar o loop
  post_progress_to_main_thread (tdata->ui_window, 1.0);

  // Limpeza final de arquivos em disco fora da UI thread
  g_rmdir_force (backup);

  // Restaura os controles e exibe notificação invocando na Main Thread
  g_main_context_invoke (NULL, invoke_import_finished_cb, tdata->ui_window);

  // Liberação da memória alocada para transporte
  g_object_unref (tdata->store);
  g_free (tdata->name_file);
  g_free (tdata);

  return NULL;
}

void
tools_ie_backup_import_by_story (GListStore *store, const gchar *name_file, gpointer ui_window, GOrmContext *context, GError **error)
{
  ImportTaskData *tdata;

  g_return_if_fail (G_IS_LIST_STORE (store));
  g_return_if_fail (context != NULL);

  tdata = g_new0 (ImportTaskData, 1);
  tdata->store     = g_object_ref (store);
  tdata->name_file = g_strdup (name_file);
  tdata->context   = context; // Presume-se thread-safe ou contexto isolado
  tdata->ui_window = ui_window;

  // Bloqueia visualmente os controles na UI antes de iniciar a Thread
  bible_import_export_set_loading (BIBLE_IMPORT_EXPORT (ui_window), TRUE);

  // Dispara a linha de execução assíncrona
  g_thread_new ("backup-import-worker", tools_ie_backup_import_thread, tdata);
}

void
tools_ie_backup_import_onclick_item (gpointer item, gpointer ie_pointer)
{
  BibleImportExport *ie = BIBLE_IMPORT_EXPORT (ie_pointer);
  ItemModelRow *row = (ItemModelRow*) item;

  if (row->bible_type == ZEFANIA_TYPE_FILE){
    bible_import_export_nav_import_push_by_tag (ie, "import-preload-zefania");
    bible_import_export_page_form_zefania_set_data (ie, G_OBJECT (row) );
  }
}

// ----------------------------------------------------------------- //
/* EXPORT */
// ----------------------------------------------------------------- //

static gboolean
invoke_export_finished_cb (gpointer user_data)
{
  BibleImportExport *ui = BIBLE_IMPORT_EXPORT (user_data);
  bible_import_export_set_loading (ui, FALSE);
  bible_import_export_show_notification (ui, _("BackUP exported successfully!"));
  return G_SOURCE_REMOVE;
}

static gpointer
tools_ie_backup_export_thread (gpointer data)
{
  ExportTaskData *tdata = (ExportTaskData *)data;
  GError *error = NULL;

  g_autofree gchar *backup = tools_ie_backup_get_dir ();
  g_autofree gchar *bible_dir = g_build_filename (g_get_user_data_dir (), "bible", NULL);
  g_autofree gchar *models_dir = g_build_filename (backup, "models", NULL);

  guint n_itens = g_list_model_get_n_items (G_LIST_MODEL (tdata->store));
  g_autoptr(GOrmQuery) all = g_orm_query_new ();
  int erro_zip = 0;
  zip_t *arquivo_zip;

  // Garante a existência das pastas físicas em disco
  g_mkdir_with_parents (bible_dir, 0755);
  g_mkdir_with_parents (backup, 0755);
  g_mkdir_with_parents (models_dir, 0755);

  // 1. Cria ou abre o arquivo .zip para escrita
  arquivo_zip = zip_open (tdata->name_file, ZIP_CREATE | ZIP_TRUNCATE, &erro_zip);
  if (!arquivo_zip) {
    g_warning ("Erro ao criar o arquivo zip de exportacao.");
    g_main_context_invoke (NULL, (GSourceFunc)invoke_export_finished_cb, tdata->ui_window);
    goto cleanup;
  }

  // 2. Loop de varredura e exportação dos modelos SQL para os CSVs
  for (guint i = 0; i < n_itens; i++)
  {
    g_autoptr(ItemModelRow) row = ITEM_MODEL_ROW (g_list_model_get_item (G_LIST_MODEL (tdata->store), i));

    if (row->selecionar)
    {
      double fraction;
      // Ativa o spinner visual da linha correspondente
      post_status_to_main_thread (row, "spinner", NULL);

      // Atualiza a barra de progresso linearmente (item atual + 1)
      fraction = (double)(i + 1) / (double)n_itens;
      post_progress_to_main_thread (tdata->ui_window, fraction);

      // Processamento pesado de IO (CSV de tabelas ou adição de caminhos)
      if (row->bible_type == ZEFANIA_TYPE_FILE) {
        g_print("TODO: ... EXPORT ZEFANIA...\n");
      }
      else if (row->bible_type == G_TYPE_NONE) {
        if (g_strcmp0 (row->modelo, "STATIC") == 0) {
          zip_add_path (arquivo_zip, bible_dir, "static");
        }
        else if (g_strcmp0 (row->modelo, "AUDIOBOOK") == 0) {
          zip_add_path (arquivo_zip, bible_dir, "audiobook");
        }
      }
      else {
        tools_ie_export (row->bible_type, models_dir, all, tdata->context, &error);
        if (error) g_clear_error (&error);
      }

      // Finaliza o estado visual da linha na UI com sucesso
      post_status_to_main_thread (row, "text", "✅");
    }
  }

  // 3. Adiciona a pasta de modelos CSV gerada para dentro do arquivo ZIP
  zip_add_path (arquivo_zip, backup, "");

  // 4. Grava, consolida e fecha o ZIP fisicamente no disco rígido
  zip_close (arquivo_zip);
  g_print ("Backup compactado com sucesso em '%s'!\n", tdata->name_file);

cleanup:
  // Força o preenchimento de 100% da barra de carregamento
  post_progress_to_main_thread (tdata->ui_window, 1.0);

  // Limpeza de segurança dos arquivos residuais do disco de forma em background
  g_rmdir_force (backup);

  // Notifica a Main Thread que o processo terminou para liberar a UI
  g_main_context_invoke (NULL, invoke_export_finished_cb, tdata->ui_window);

  // Liberação final das referências de memória
  g_object_unref (tdata->store);
  g_free (tdata->name_file);
  g_free (tdata);

  return NULL;
}

void
tools_ie_backup_export_by_story (GListStore *store, const gchar *name_file, gpointer ui_window, GOrmContext *context, GError **error)
{
  ExportTaskData *tdata;

  g_return_if_fail (G_IS_LIST_STORE (store));
  g_return_if_fail (context != NULL);

  tdata = g_new0 (ExportTaskData, 1);
  tdata->store = g_object_ref (store);
  tdata->name_file = g_strdup (name_file);
  tdata->context = context;
  tdata->ui_window = ui_window;

  // Bloqueia os controles na UI e exibe o spinner global antes de iniciar a Thread
  bible_import_export_set_loading (BIBLE_IMPORT_EXPORT (ui_window), TRUE);

  // Dispara a linha de execução assíncrona para exportação
  g_thread_new ("backup-export-worker", tools_ie_backup_export_thread, tdata);
}
