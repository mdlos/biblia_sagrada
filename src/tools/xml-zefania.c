/* xml-zefania.c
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
#include "config.h"

#include "xml-zefania.h"

#include <glib/gi18n.h>
#include <libxml/parser.h>
#include <libxml/xpath.h>
#include <gio/gio.h>

#include "../models/bibleVersion.h"
#include "../models/bibleBook.h"
#include "../models/bibleAuthorNote.h"
#include "../models/bibleNote.h"
#include "../models/bibleVerse.h"

struct _ZefaniaFile {
  GObject parent_instance;

  gchar* filename;
  Version *version;
  //AuthorNote   *author;

  xmlDocPtr doc;
  xmlXPathContextPtr xpath_ctx;

  gboolean transaction_active;
};

G_DEFINE_FINAL_TYPE (ZefaniaFile, zefania_file, G_TYPE_OBJECT)

enum {
  PROP_VERSION = 1,
  N_PROPERTIES
};

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };

static void
zefania_file_get_property (GObject *object, guint property_id, GValue *value, GParamSpec *pspec)
{
  ZefaniaFile *self = ZEFANIA_FILE (object);
  switch (property_id) {
    case PROP_VERSION: g_value_set_object (value, self->version); break;
    default: G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec); break;
  }
}

static void
zefania_file_set_property (GObject *object, guint property_id, const GValue *value, GParamSpec *pspec)
{
  ZefaniaFile *self = ZEFANIA_FILE (object);
  switch (property_id) {
    case PROP_VERSION:
      self->version = BIBLE_VERSION (g_value_get_object (value));
      break;
    default: G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec); break;
  }
}

static void
zefania_file_finalize (GObject *object)
{
  ZefaniaFile *self = ZEFANIA_FILE (object);

  if (self->version != NULL)
    g_object_unref (self->version);

  g_free (self->filename);

  if (self->xpath_ctx) {
    xmlXPathFreeContext (self->xpath_ctx);
  }

  if (self->doc) {
    xmlFreeDoc (self->doc);
  }

  G_OBJECT_CLASS (zefania_file_parent_class)->finalize (object);
}

static void
zefania_file_class_init (ZefaniaFileClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->get_property = zefania_file_get_property;
  object_class->set_property = zefania_file_set_property;
  object_class->finalize = zefania_file_finalize;

  obj_properties[PROP_VERSION] = g_param_spec_object ("version", "version", "Version", BIBLE_TYPE_VERSION, G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);
}

static void
zefania_file_init (ZefaniaFile *self)
{
  self->version = NULL;
  self->filename = NULL;
  self->doc = NULL;
  self->xpath_ctx = NULL;

  self->transaction_active = FALSE;

}

ZefaniaFile *
zefania_file_new (const gchar *filename)
{
  ZefaniaFile *self;

  g_return_val_if_fail (filename != NULL, NULL);

  self = g_object_new (ZEFANIA_TYPE_FILE, NULL);
  self->filename = g_strdup (filename);

  return self;
}

gboolean
zefania_file_open (ZefaniaFile *self, GError **error)
{
  g_return_val_if_fail (ZEFANIA_IS_FILE (self), FALSE);
  g_return_val_if_fail (self->filename != NULL, FALSE);

  xmlInitParser ();

  self->doc = xmlReadFile (self->filename, NULL, 0);
  if (self->doc == NULL) {
    g_set_error (error, G_FILE_ERROR, G_FILE_ERROR_FAILED,
                 "Não foi possível ler ou parsear o arquivo XML: %s", self->filename);
    return FALSE;
  }

  self->xpath_ctx = xmlXPathNewContext (self->doc);
  if (self->xpath_ctx == NULL) {
    g_set_error (error, G_FILE_ERROR, G_FILE_ERROR_FAILED,
                 "Falha ao criar o contexto XPath para o arquivo: %s", self->filename);
    xmlFreeDoc (self->doc);
    self->doc = NULL;
    return FALSE;
  }

  return TRUE;
}

gchar *
zefania_file_get_metadata (ZefaniaFile *self, const gchar *expression)
{
  xmlXPathObjectPtr result;
  gchar *value = NULL;

  g_return_val_if_fail (ZEFANIA_IS_FILE (self), NULL);
  g_return_val_if_fail (self->xpath_ctx != NULL, NULL);
  g_return_val_if_fail (expression != NULL, NULL);

  result = xmlXPathEvalExpression ((const xmlChar *)expression, self->xpath_ctx);
  if (result == NULL) return NULL;

  if (!xmlXPathNodeSetIsEmpty (result->nodesetval)) {
    xmlNodePtr node = result->nodesetval->nodeTab[0];
    xmlChar *content = xmlNodeGetContent (node);
    if (content) {
      value = g_strdup ((const gchar *)content);
      xmlFree (content);
    }
  }

  xmlXPathFreeObject (result);
  return value;
}

/*
xmlXPathContextPtr
zefania_file_get_context (ZefaniaFile *self)
{
  g_return_val_if_fail (ZEFANIA_IS_FILE (self), NULL);
  return self->xpath_ctx;
}
*/

void
zefania_file_populate_author (ZefaniaFile *zfile, AuthorNote *author)
{
  gchar *a_uid;
  gchar *a_full_name;
  gchar *a_public_name;

  // Validação de segurança dos ponteiros de entrada
  g_return_if_fail (ZEFANIA_IS_FILE (zfile));
  g_return_if_fail (zfile->xpath_ctx != NULL);
  g_return_if_fail (author != NULL);

  // Extrai as informações dos metadados do arquivo XML
  a_uid         = zefania_file_get_metadata (zfile, "//INFORMATION/identifier");
  a_full_name   = zefania_file_get_metadata (zfile, "//INFORMATION/creator");
  a_public_name = zefania_file_get_metadata (zfile, "//INFORMATION/publisher");

  // Alimenta o GObject AuthorNote com os dados obtidos ou fallbacks padrão
  bible_author_note_set_uid (author, a_uid);

  bible_author_note_set_full_name (author, a_full_name ? a_full_name : "");

  // Se não houver publicador, define um nome internacionalizado padrão
  bible_author_note_set_public_name (author, a_public_name ? a_public_name : _("Public Author"));

  bible_author_note_set_date_birth (author, "1977-01-01");
  bible_author_note_set_email (author, NULL);

  // Libera a memória alocada pelas strings temporárias para evitar vazamentos (Memory Leaks)
  g_free (a_uid);
  g_free (a_full_name);
  g_free (a_public_name);
}

/**
 * zefania_file_load_audiobooks:
 * @zfile: Um objeto #ZefaniaFile válido e aberto.
 *
 * Varre o arquivo XML em busca de todas as tags <AUDIOBOOK>, capturando a URL,
 * o tipo do formato, além do número do livro e do capítulo correspondentes.
 * <AUDIOBOOK type="mp3">url</AUDIOBOOK> Navigation create filter books...
 *
 * Returns: (transfer full) (element-type GHashTable): Um GPtrArray contendo
 * GHashTable com os metadados de cada audiobook, ou NULL em caso de erro.
 */
GPtrArray *
zefania_file_load_audiobooks (ZefaniaFile *zfile)
{
  GPtrArray *audiobooks_array;
  xmlXPathObjectPtr result;

  // 1. Validações de segurança obrigatórias
  g_return_val_if_fail (ZEFANIA_IS_FILE (zfile), NULL);
  g_return_val_if_fail (zfile->xpath_ctx != NULL, NULL);

  // 2. Executa a busca de todas as tags <AUDIOBOOK> independentemente de onde estejam
  result = xmlXPathEvalExpression ((const xmlChar *)"//BIBLEBOOK/CHAPTER/AUDIOBOOK", zfile->xpath_ctx);
  if (result == NULL) return NULL;

  // Inicializa o array definindo a função de liberação automática para os Hash Tables internos
  audiobooks_array = g_ptr_array_new_with_free_func ((GDestroyNotify) g_hash_table_unref);

  if (!xmlXPathNodeSetIsEmpty (result->nodesetval)) {
    int nr_nodes = result->nodesetval->nodeNr;

    for (int i = 0; i < nr_nodes; i++) {
      xmlNodePtr audio_node = result->nodesetval->nodeTab[i];
      xmlNodePtr chap_node  = audio_node->parent;
      xmlNodePtr book_node  = chap_node->parent;

      // Extrai os atributos estruturais dos nós pais
      xmlChar *b_number_str = xmlGetProp (book_node, (const xmlChar *)"bnumber");
      xmlChar *c_number_str = xmlGetProp (chap_node, (const xmlChar *)"cnumber");

      // Extrai o atributo e o conteúdo de texto do próprio <AUDIOBOOK>
      xmlChar *audio_type   = xmlGetProp (audio_node, (const xmlChar *)"type");
      xmlChar *audio_url    = xmlNodeGetContent (audio_node);

      // Cria uma tabela Hash para agrupar os metadados deste áudio específico
      // Configura para liberar as chaves e valores da memória automaticamente ao destruir a tabela
      GHashTable *audio_meta = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);

      // Insere os dados normalizados como strings na tabela hash
      g_hash_table_insert (audio_meta, g_strdup ("bnumber"), g_strdup (b_number_str ? (const gchar *)b_number_str : "0"));
      g_hash_table_insert (audio_meta, g_strdup ("cnumber"), g_strdup (c_number_str ? (const gchar *)c_number_str : "0"));
      g_hash_table_insert (audio_meta, g_strdup ("type"),    g_strdup (audio_type   ? (const gchar *)audio_type   : "mp3"));
      g_hash_table_insert (audio_meta, g_strdup ("url"),     g_strdup (audio_url    ? (const gchar *)audio_url    : ""));

      // Adiciona o elemento ao array principal
      g_ptr_array_add (audiobooks_array, audio_meta);

      // Libera os ponteiros alocados pela Libxml2 neste ciclo do loop
      if (b_number_str) xmlFree (b_number_str);
      if (c_number_str) xmlFree (c_number_str);
      if (audio_type)   xmlFree (audio_type);
      if (audio_url)    xmlFree (audio_url);
    }
  }

  // Libera o objeto de contexto do XPath
  xmlXPathFreeObject (result);

  return audiobooks_array;
}

static gchar*
zefania_file_audio_book_get_dir (guint           cNumber,
                                 const gchar     *locale){
  gchar *book_text;
  gchar *audiobook_dir;
  const gchar *user_data_dir = g_get_user_data_dir();
  book_text = g_strdup_printf("%d", cNumber );

  audiobook_dir = g_build_filename(user_data_dir, "bible", "audiobook", locale, book_text, NULL);

  g_free (book_text);

  return audiobook_dir;
}

/**
 * zefania_file_download_audiobook:
 * @url: A URL remota do arquivo MP3 (ex: http://.../arquivo.mp3)
 * @audiobook: O objeto #BibleAudioBook correspondente ao capítulo.
 * @error: Retorno de erro do GLib (GError **).
 *
 * Faz o download do arquivo a partir da URL e o salva no diretório correto,
 * nomeando o arquivo com base no nome do livro e número do capítulo.
 *
 * Returns: TRUE se o download foi bem-sucedido, FALSE caso contrário.
 */
gboolean
zefania_file_download_audiobook (const gchar     *url,
                                 const gchar     *bname,
                                 guint           cNumber,
                                 const gchar     *locale,
                                 GError          **error)
{
  gchar *dest_dir = NULL;
  gchar *filename = NULL;
  gchar *dest_path = NULL;
  GFile *remote_file = NULL;
  GFile *local_file = NULL;
  GFile *local_dir = NULL;
  GFileInputStream *input_stream = NULL;
  GFileOutputStream *output_stream = NULL;
  gssize bytes_copied;
  gboolean success = FALSE;

  // 1. Validações de segurança básicas
  g_return_val_if_fail (url != NULL && *url != '\0', FALSE);
  g_return_val_if_fail (error == NULL || *error == NULL, FALSE);

  // 2. Obtém o diretório
  dest_dir = zefania_file_audio_book_get_dir (cNumber, locale);

  // 3. Garante que a árvore de diretórios exista localmente (equivalente a mkdir -p)
  local_dir = g_file_new_for_path (dest_dir);
  if (!g_file_make_directory_with_parents (local_dir, NULL, error)) {
    // Se o erro for que o diretório já existe, podemos ignorar e continuar
    if (error && (*error)->code == G_IO_ERROR_EXISTS) {
      g_clear_error (error);
    } else {
      g_object_unref (local_dir);
      g_free (dest_dir);
      return FALSE;
    }
  }
  g_object_unref (local_dir);

  // 4. Formata o nome do arquivo (Ex: "Gênesis 01.mp3")
  // Assume que seu audiobook->book possui a propriedade bName e o capítulo possui cNumber
  filename = g_strdup_printf ("%s %02d.mp3", bname, cNumber);

  // 5. Constrói o caminho completo do arquivo de destino
  dest_path = g_build_filename (dest_dir, filename, NULL);
  local_file = g_file_new_for_path (dest_path);

  // 6. Prepara o arquivo remoto (GIO resolve protocolos http://, https://, ftp:// automaticamente)
  remote_file = g_file_new_for_uri (url);

  // 7. Abre o fluxo de leitura remoto e o fluxo de escrita local
  input_stream = g_file_read (remote_file, NULL, error);
  if (input_stream == NULL) goto out;

  // Abre o arquivo local para escrita (substitui se já existir)
  output_stream = g_file_replace (local_file, NULL, FALSE, G_FILE_CREATE_NONE, NULL, error);
  if (output_stream == NULL) goto out;

  // 8. Realiza a cópia dos dados do Stream de Entrada para o de Saída (Bufferizado internamente)
  bytes_copied = g_output_stream_splice (G_OUTPUT_STREAM (output_stream),
                                         G_INPUT_STREAM (input_stream),
                                         G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE |
                                         G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET,
                                         NULL, error);

  if (bytes_copied >= 0) {
    g_print ("Download concluído com sucesso: %s\n", dest_path);
    success = TRUE;
  }

out:
  // 9. Limpeza de memória e desalocação dos ponteiros GIO/GLib
  if (input_stream)  g_object_unref (input_stream);
  if (output_stream) g_object_unref (output_stream);
  if (remote_file)   g_object_unref (remote_file);
  if (local_file)    g_object_unref (local_file);

  g_free (dest_dir);
  g_free (filename);
  g_free (dest_path);

  return success;
}

Version *
zefania_file_get_version (ZefaniaFile *zfile, gboolean forced)
{
  gchar *v_name;
  gchar *v_code;
  gchar *v_locale;

  // Garante que o objeto passado é válido e que o arquivo foi aberto com sucesso
  g_return_val_if_fail (ZEFANIA_IS_FILE (zfile), NULL);
  g_return_val_if_fail (zfile->xpath_ctx != NULL, NULL);

  if (zfile->version!=NULL && forced){
    g_object_unref (zfile->version);
  }

  if (zfile->version)
    return zfile->version;

  zfile->version = bible_version_new ();

  v_name = zefania_file_get_metadata (zfile, "/XMLBIBLE/@biblename");
  if (!v_name) {
    v_name = zefania_file_get_metadata (zfile, "//INFORMATION/title");
  }

  v_code   = zefania_file_get_metadata (zfile, "//INFORMATION/identifier");
  v_locale = zefania_file_get_metadata (zfile, "//INFORMATION/language");

  // Alimenta o GObject Version
  bible_version_set_version (zfile->version, v_name);
  bible_version_set_code    (zfile->version, v_code);
  bible_version_set_locale  (zfile->version, v_locale);

  // Libera as strings locais para evitar vazamento de memória (Memory Leak)
  g_free (v_name);
  g_free (v_code);
  g_free (v_locale);

  return zfile->version;
}

GPtrArray *
zefania_file_load_bible_books (ZefaniaFile *zfile, const gchar *locale)
{
  GPtrArray *books_array;
  xmlXPathObjectPtr result;

  g_return_val_if_fail (ZEFANIA_IS_FILE (zfile), NULL);
  g_return_val_if_fail (zfile->xpath_ctx != NULL, NULL);

  result = xmlXPathEvalExpression ((const xmlChar *)"//BIBLEBOOK", zfile->xpath_ctx);
  if (result == NULL) return NULL;

  books_array = g_ptr_array_new_with_free_func ((GDestroyNotify) g_object_unref);

  if (!xmlXPathNodeSetIsEmpty (result->nodesetval)) {
    int nr_nodes = result->nodesetval->nodeNr;

    for (int i = 0; i < nr_nodes; i++) {
      xmlNodePtr book_node = result->nodesetval->nodeTab[i];

      // Extrai os atributos da tag <BIBLEBOOK>
      xmlChar *b_number_str = xmlGetProp (book_node, (const xmlChar *)"bnumber");
      xmlChar *b_name_str   = xmlGetProp (book_node, (const xmlChar *)"bname");
      xmlChar *b_sname_str  = xmlGetProp (book_node, (const xmlChar *)"bsname");

      Book *book = g_object_new (BIBLE_TYPE_BOOK, NULL);

      bible_book_set_locale (book, locale);
      bible_book_set_bNumber (book, (guint) g_ascii_strtoull ((const gchar *)b_number_str, NULL, 10));
      bible_book_set_bName (book, (const gchar *)b_name_str);
      bible_book_set_bsName (book, (const gchar *)b_sname_str);

      g_ptr_array_add (books_array, book);

      if (b_number_str) xmlFree (b_number_str);
      if (b_name_str)   xmlFree (b_name_str);
      if (b_sname_str)  xmlFree (b_sname_str);
    }
  }

  xmlXPathFreeObject (result);

  return books_array;
}

static gchar *
zefania_file_process_and_save_notes (const gchar *v_text,
                                     guint        b_num,
                                     guint        c_num,
                                     guint        v_num,
                                     Version     *version,
                                     AuthorNote  *author,
                                     GOrmContext *context)
{
  GRegex *regex_extract;
  GMatchInfo *match_info = NULL;
  GRegex *regex_br;
  GRegex *regex_clean;
  gchar *clean_text;
  gchar *final_text;

  if (v_text == NULL || *v_text == '\0')
    return g_strdup ("");

  // Regex para capturar o conteúdo entre as marcações do Zefania
  regex_extract = g_regex_new ("__a__FOOTNOTE__a__(.*?)__b__FOOTNOTE__b__", G_REGEX_DOTALL, 0, NULL);

  if (regex_extract != NULL) {
    g_regex_match (regex_extract, v_text, 0, &match_info);

    while (g_match_info_matches (match_info)) {
      gchar *note_content = g_match_info_fetch (match_info, 1);

      if (note_content && *note_content != '\0') {
        // Remove espaços extras nas pontas do texto capturado
        gchar *trimmed_note = g_strstrip (note_content);

        if (*trimmed_note != '\0' && author != NULL) {
          GDateTime *now;
          gchar *now_str;
          Note *bible_note = bible_note_new ();

          bible_note_set_bNumber (bible_note, b_num);
          bible_note_set_cNumber (bible_note, c_num);
          bible_note_set_vNumber (bible_note, v_num);
          bible_note_set_note    (bible_note, trimmed_note);
          bible_note_set_locale  (bible_note, bible_version_get_locale (version));

          bible_note_set_author_uid (bible_note, bible_author_note_get_uid (author));

          // Define a data atual de modificação
          now = g_date_time_new_now_local ();
          now_str = g_date_time_format (now, "%Y-%m-%d %H:%M:%S");
          bible_note_set_changeDt (bible_note, now_str);

          // Salva no banco usando LibGORM
          g_orm_models_save (G_ORM_MODELS (bible_note), context);

          g_object_unref (bible_note);
          g_free (now_str);
          g_date_time_unref (now);
        }
      }
      g_free (note_content);
      g_match_info_next (match_info, NULL);
    }
    g_match_info_free (match_info);
  }

  // Cria um segundo Regex para limpar completamente as marcações do texto do versículo
  regex_clean = g_regex_new ("\\s*__a__FOOTNOTE__a__.*?__b__FOOTNOTE__b__\\s*", G_REGEX_DOTALL, 0, NULL);
  clean_text = g_regex_replace (regex_clean, v_text, -1, 0, " ", 0, NULL);

  // Substitui qualquer variação de <br>, <BR>, <br/>, <BR/> por uma quebra de linha real (\n)
  regex_br = g_regex_new ("<[Bb][Rr]\\s*/?>", 0, 0, NULL);
  if (regex_br != NULL) {
    final_text = g_regex_replace (regex_br, clean_text, -1, 0, "\n", 0, NULL);
    g_free (clean_text);
  } else {
    final_text = clean_text;
  }

  g_regex_unref (regex_extract);
  g_regex_unref (regex_clean);

  if (regex_br)
    g_regex_unref (regex_br);

  // Normaliza espaços duplicados que possam ter sobrado
  return g_strstrip (final_text);
}


void
zefania_file_save_bible_verses (ZefaniaFile  *zfile,
                                AuthorNote   *author,
                                gboolean     overwrite,
                                gboolean     commit,
                                GOrmContext  *context,
                                GError      **error)
{
  xmlXPathObjectPtr result;
  GOrmDatabase *database;

  // 1. Validações de segurança obrigatórias
  g_return_if_fail (ZEFANIA_IS_FILE (zfile));
  g_return_if_fail (zfile->xpath_ctx != NULL);
  g_return_if_fail (zfile->version != NULL);
  g_return_if_fail (context != NULL);
  g_return_if_fail (error == NULL || *error == NULL);

  if (zfile->transaction_active)
    return;

  // 2. Obtém o objeto Database associado ao contexto
  database = g_orm_context_get_database (context);
  g_return_if_fail (database != NULL);

  // 3. Executa a busca dos nós no XML via XPath
  result = xmlXPathEvalExpression ((const xmlChar *)"//BIBLEBOOK/CHAPTER/VERS", zfile->xpath_ctx);
  if (result == NULL) {
    g_set_error (error, G_FILE_ERROR, G_FILE_ERROR_FAILED, "Falha ao executar expressão XPath para versículos");
    return;
  }

  if (!xmlXPathNodeSetIsEmpty (result->nodesetval)) {
    int nr_nodes = result->nodesetval->nodeNr;

    g_print ("Iniciando a persistência em lote de %d versículos...\n", nr_nodes);

    // 4. Abre a transação usando o método exato da documentação
    if (commit){
      if (!g_orm_database_transaction_open (database, error)) {
        g_printerr ("Falha ao abrir transação no banco de dados\n");
        xmlXPathFreeObject (result);
        return;
      }
      zfile->transaction_active = TRUE;
    }

    for (int i = 0; i < nr_nodes; i++) {
      xmlNodePtr vers_node = result->nodesetval->nodeTab[i];
      xmlNodePtr chap_node = vers_node->parent;
      xmlNodePtr book_node = chap_node->parent;

      guint b_num, c_num, v_num;

      // Extração de propriedades de texto do XML
      xmlChar *v_number_str = xmlGetProp (vers_node, (const xmlChar *)"vnumber");
      xmlChar *c_number_str = xmlGetProp (chap_node, (const xmlChar *)"cnumber");
      xmlChar *b_number_str = xmlGetProp (book_node, (const xmlChar *)"bnumber");
      xmlChar *v_text_xml   = xmlNodeGetContent (vers_node);

      g_autofree gchar* v_text = NULL;

      // Instancia o GObject do Versículo
      Verse *verse = g_object_new (BIBLE_TYPE_VERSE, NULL);

      // Configura os relacionamentos e metadados básicos
      bible_verse_set_version_id (verse, bible_version_get_id(zfile->version) );
      bible_verse_set_locale (verse, bible_version_get_locale(zfile->version));

      // Conversões seguras utilizando rotinas GLib
      b_num = b_number_str ? (guint) g_ascii_strtoull ((const gchar *)b_number_str, NULL, 10) : 0;
      c_num = c_number_str ? (guint) g_ascii_strtoull ((const gchar *)c_number_str, NULL, 10) : 0;
      v_num = v_number_str ? (guint) g_ascii_strtoull ((const gchar *)v_number_str, NULL, 10) : 0;

      bible_verse_set_bNumber (verse, b_num);
      bible_verse_set_cNumber (verse, c_num);
      bible_verse_set_vNumber (verse, v_num);

      v_text = zefania_file_process_and_save_notes ((const gchar *) v_text_xml,
                                                    b_num, c_num, v_num,
                                                    zfile->version, author,
                                                    context);
      bible_verse_set_vText   (verse, v_text);

      g_orm_models_save (G_ORM_MODELS (verse), context);

      g_object_unref (verse);
      if (v_number_str) xmlFree (v_number_str);
      if (c_number_str) xmlFree (c_number_str);
      if (b_number_str) xmlFree (b_number_str);
      if (v_text_xml)   xmlFree (v_text_xml);
    }

    if (commit){
      g_orm_database_transaction_commit (database, error);
      if (error && *error!=NULL) {
        zfile->transaction_active = FALSE;
        g_printerr ("Erro ao commitar transação, aplicando rollback...\n");
        g_orm_database_transaction_rollback (database, NULL);
        xmlXPathFreeObject (result);
        return;
      }
    }

    g_print ("Todos os versículos foram sincronizados com o banco com sucesso!\n");
  }

  if (commit)
    zfile->transaction_active = FALSE;
  xmlXPathFreeObject (result);
}

void
zefania_file_close (ZefaniaFile *self)
{
  g_return_if_fail (ZEFANIA_IS_FILE (self));

  // Desaloca o contexto XPath imediatamente
  if (self->xpath_ctx) {
    xmlXPathFreeContext (self->xpath_ctx);
    self->xpath_ctx = NULL;
  }

  // Libera o documento XML (árvore DOM em memória)
  if (self->doc) {
    xmlFreeDoc (self->doc);
    self->doc = NULL;
  }
}

void
zefania_file_parser_init (void)
{
  xmlInitParser();
}

void
zefania_file_parser_cleanup (void)
{
  xmlCleanupParser();
}

/*
const gchar*
get_xpath_value (xmlXPathContextPtr context, const xmlChar* xpath_expr) {

  g_autofree gchar *value = NULL;
  xmlXPathObjectPtr result = xmlXPathEvalExpression(xpath_expr, context);

  if (result == NULL) return NULL;

  if (!xmlXPathNodeSetIsEmpty(result->nodesetval)) {
      xmlNodePtr node = result->nodesetval->nodeTab[0];
      // Extrai o conteúdo do nó ou o valor do atributo
      xmlChar *content = xmlNodeGetContent(node);
      if (content) {
          value = g_strdup((const gchar*)content);
          xmlFree(content);
      }
  }

  xmlXPathFreeObject(result);
  return g_strdup(value);
}

Version*
zefania_get_version (const gchar *filename)
{
  const gchar *biblename;
  Version *version = NULL;
  xmlDocPtr doc;
  xmlXPathContextPtr xpath_ctx;

  xmlInitParser();

  doc = xmlReadFile(filename, NULL, 0);

  if (doc == NULL) {
    g_printerr("Erro: Não foi possível ler o arquivo %s\n", filename);
    return NULL;
  }

  xpath_ctx = xmlXPathNewContext(doc);
  if (xpath_ctx == NULL) {
    g_printerr("Erro: Falha ao criar contexto XPath\n");
    xmlFreeDoc(doc);
    return NULL;
  }

  version = bible_version_new ();

  biblename = get_xpath_value (xpath_ctx, (const xmlChar*)"/XMLBIBLE/@biblename");
  if (!biblename) {
    biblename = get_xpath_value (xpath_ctx, (const xmlChar*)"//INFORMATION/title");
  }

  bible_version_set_version (version, biblename);

  bible_version_set_code (version, get_xpath_value(xpath_ctx, (const xmlChar*)"//INFORMATION/identifier"));
  bible_version_set_locale (version, get_xpath_value(xpath_ctx, (const xmlChar*)"//INFORMATION/language"));

  xmlXPathFreeContext(xpath_ctx);
  xmlFreeDoc(doc);
  xmlCleanupParser();

  return version;
}

GPtrArray*
zefania_load_bible_books (const gchar *filename, const gchar *locale)
{
  GPtrArray *books_array;

  xmlDocPtr doc;
  xmlXPathContextPtr xpath_ctx;
  xmlXPathObjectPtr result;

  xmlInitParser();

  doc = xmlReadFile(filename, NULL, 0);

  if (doc == NULL) {
    g_printerr("Erro: Não foi possível ler o arquivo %s\n", filename);
    return NULL;
  }

  xpath_ctx = xmlXPathNewContext(doc);
  if (xpath_ctx == NULL) {
    g_printerr("Erro: Falha ao criar contexto XPath\n");
    xmlFreeDoc(doc);
    return NULL;
  }

  result = xmlXPathEvalExpression((const xmlChar*)"//BIBLEBOOK", xpath_ctx);

  if (result == NULL){
    xmlXPathFreeContext(xpath_ctx);
    xmlFreeDoc(doc);
    xmlCleanupParser();
    return NULL;
  }

  books_array = g_ptr_array_new_with_free_func((GDestroyNotify)g_object_unref);

  if (!xmlXPathNodeSetIsEmpty(result->nodesetval)) {
    int nr_nodes = result->nodesetval->nodeNr;

    for (int i = 0; i < nr_nodes; i++) {
      xmlNodePtr book_node = result->nodesetval->nodeTab[i];

      xmlChar *b_number_str = xmlGetProp(book_node, (const xmlChar*)"bnumber");
      xmlChar *b_name_str   = xmlGetProp(book_node, (const xmlChar*)"bname");
      xmlChar *b_sname_str  = xmlGetProp(book_node, (const xmlChar*)"bsname");

      Book *book = g_object_new(BIBLE_TYPE_BOOK, NULL);

      bible_book_set_locale  (book, locale);
      bible_book_set_bNumber (book, ((guint)g_ascii_strtoull((const gchar*)b_number_str, NULL, 10)) );
      bible_book_set_bName   (book, (const gchar*)b_name_str);
      bible_book_set_bsName  (book, (const gchar*)b_sname_str);

      g_ptr_array_add(books_array, book);

      if (b_number_str) xmlFree(b_number_str);
      if (b_name_str)   xmlFree(b_name_str);
      if (b_sname_str)  xmlFree(b_sname_str);
    }
  }

  xmlXPathFreeObject(result);

  xmlXPathFreeContext(xpath_ctx);
  xmlFreeDoc(doc);
  xmlCleanupParser();

  return books_array;
}

void
zefania_file_save (void)
{
  xmlXPathObjectPtr verse_result = xmlXPathEvalExpression((const xmlChar*)"//BIBLEBOOK/CHAPTER/VERS", xpath_ctx);

  if (verse_result && !xmlXPathNodeSetIsEmpty(verse_result->nodesetval)) {
    int nr_verses = verse_result->nodesetval->nodeNr;

    for (int i = 0; i < nr_verses; i++) {
      xmlNodePtr vers_node = verse_result->nodesetval->nodeTab[i];
      xmlNodePtr chap_node = vers_node->parent;
      xmlNodePtr book_node = chap_node->parent;

      // Extrai atributos do versículo, capítulo e livro
      xmlChar *v_num_str  = xmlGetProp(vers_node, (const xmlChar*)"vnumber");
      xmlChar *c_num_str  = xmlGetProp(chap_node, (const xmlChar*)"cnumber");
      xmlChar *b_num_str  = xmlGetProp(book_node, (const xmlChar*)"bnumber");
      xmlChar *v_text_xml = xmlNodeGetContent(vers_node);

      // Instancia o GObject do Versículo
      Verse *verse = g_object_new(BIBLE_TYPE_VERSE, NULL);

      // Preenche os dados relacionais básicos
      verse->version_id = version->id; // ID que veio do g_orm_save anterior!
      verse->locale     = g_strdup(version->locale);

      verse->bNumber = b_num_str ? (guint)g_ascii_strtoull((const gchar*)b_num_str, NULL, 10) : 0;
      verse->cNumber = c_num_str ? (guint)g_ascii_strtoull((const gchar*)c_num_str, NULL, 10) : 0;
      verse->vNumber = v_num_str ? (guint)g_ascii_strtoull((const gchar*)v_num_str, NULL, 10) : 0;
      verse->vText   = v_text_xml ? g_strdup((const gchar*)v_text_xml) : NULL;


      // 2. Salva o versículo individualmente usando a libgorm
      if (!g_orm_save(gorm_ctx, G_ORM_MODELS(verse), &error)) {
          g_printerr("Erro ao salvar versículo %u: %s\n", verse->vNumber, error->message);
          g_clear_error(&error);
      }

      // Limpeza de memória do loop
      g_object_unref(verse);
      if (v_num_str)  xmlFree(v_num_str);
      if (c_num_str)  xmlFree(c_num_str);
      if (b_num_str)  xmlFree(b_num_str);
      if (v_text_xml) xmlFree(v_text_xml);
    }
  }
  if (verse_result) xmlXPathFreeObject(verse_result);
}
 */
