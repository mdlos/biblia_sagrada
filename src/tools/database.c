/* database.c
 *
 * Copyright 2026 https://gitlab.com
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

#include "config.h"

#include <gtk/gtk.h>
#include <glib.h>
#include <libgda/libgda.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libpeas.h>

#include <libgorm.h>

#include "bible-module-plugin.h"
#include "database.h"
#include "tools_ie_zip.h"
#include "tools_context.h"

#include "../gui/bible-window.h"

#include "../models/bibleBook.h"
#include "../models/bibleRefs.h"
#include "../models/bibleVerse.h"
#include "../models/biblePromises.h"

static GMutex db_update_mutex;

typedef struct {
  GtkWidget *progress_bar;
  GtkWidget *box_content;
  BibleWindow *janela_principal;
} AppTaskData;


static void tools_database_migrations (void);

static void update_progress_safe (GtkWidget *progress_bar, gdouble fraction);
/*
 * Copiamos os banco para a pasta pessoal caso não tenha sido copiado antes
 */
/*
static GOrmDatabase*
tools_database_load (GError **error){
  GOrmDatabase *database = NULL;
  const gchar *user_data_dir = g_get_user_data_dir();
  gchar *app_dir = g_build_filename(user_data_dir, "bible", NULL);
  g_mkdir_with_parents(app_dir, 0755);

  //TODO caso ainda não foi criado o precisamos copiar o banco de dados...
  //tools_database_update (gpointer task_data, error);
  // g_get_language_names()[0]

  database = g_orm_database_new (GORM_DATABASE_PROVIDER_SQLITE, app_dir, "", "", "");
  g_orm_database_set_db_name (database, APPLICATION_ID".db");

  g_free(app_dir);

  return database;
}
*/

gchar*
tools_database_get_caminho_db_final (void){
  gchar *caminho_db_final;
  const gchar *user_data_dir = g_get_user_data_dir();
  gchar *app_dir = g_build_filename(user_data_dir, "bible", NULL);

  caminho_db_final = g_build_filename(app_dir, APPLICATION_ID".db", NULL);
  g_free (app_dir);
  return caminho_db_final;
}


gchar*
tools_database_get_caminho_db_original (void){
  return g_build_filename(APPLICATION_DATADIR, "data", APPLICATION_ID".db", NULL);
}

gboolean
tools_database_caminho_db_final_test (void)
{
  gchar* caminho_db_final = tools_database_get_caminho_db_final();

  if (!g_file_test(caminho_db_final, G_FILE_TEST_EXISTS)) {
    g_free(caminho_db_final);
    return FALSE;
  }

  // TODO Verificar se o tamanho é maior que 0, e se o acesso e permissões são compatíveis...

  g_free(caminho_db_final);
  return TRUE;
}

void
tools_database_update (gpointer task_data, GError **error){
  const gchar *user_data_dir;
  gchar *app_dir;
  g_autofree gchar* caminho_db_final = NULL;

 // gchar* create_sql = g_build_filename(APPLICATION_DATADIR, "data", "create.sql", NULL);

  AppTaskData *data;

  if (!g_mutex_trylock (&db_update_mutex)){
    g_message ("Atualização do banco de dados já está em andamento. Ignorando chamada duplicada.");
    return;
  }

  user_data_dir = g_get_user_data_dir();
  app_dir = g_build_filename(user_data_dir, "bible", NULL);
  caminho_db_final = tools_database_get_caminho_db_final();

  data = (AppTaskData *)task_data;

  g_mkdir_with_parents(app_dir, 0755);
  g_free(app_dir);

  if (data != NULL && data->progress_bar != NULL)
    gtk_progress_bar_set_fraction (GTK_PROGRESS_BAR (data->progress_bar), 0.1);

  if (!g_file_test(caminho_db_final, G_FILE_TEST_EXISTS)) {
    g_autofree gchar *caminho_db_original = tools_database_get_caminho_db_original();
    gchar *conteudo_banco = NULL;
    gsize tamanho_banco;

    if (data != NULL)
        update_progress_safe (data->progress_bar, 0.5);

    // Lê o arquivo original instalado pelo Flatpak em /app/share/...
    if (g_file_get_contents(caminho_db_original, &conteudo_banco, &tamanho_banco, error)) {
        // Grava na pasta local do usuário com permissão de escrita
        g_file_set_contents(caminho_db_final, conteudo_banco, tamanho_banco, error);
        g_free(conteudo_banco);
    }

    if (*error != NULL) {
      g_warning ("Erro ao duplicar o banco de dados: %s\n", ((GError*)*error)->message);
      // gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(data->progress_bar), 0.0);
      g_mutex_unlock (&db_update_mutex);
      return;
    }
  }

  if (data != NULL)
    update_progress_safe (data->progress_bar, 0.9);

  tools_database_migrations ();
  g_mutex_unlock (&db_update_mutex);
}

/*
static gboolean
animar_barra_progresso (gpointer user_data) {
  GtkWidget *progress_bar = GTK_WIDGET(user_data);

  // Faz o bloco luminoso da barra se mover continuamente
  gtk_progress_bar_pulse(GTK_PROGRESS_BAR(progress_bar));

  // Retorna TRUE para continuar chamando esta função até ser cancelada
  return G_SOURCE_CONTINUE;
}
*/

// 1. Esta função roda inteiramente na THREAD EM SEGUNDO PLANO
static void
database_update_thread_func (GTask        *task,
                             gpointer      source_object,
                             gpointer      task_data,
                             GCancellable *cancellable) {
  GError *error = NULL;

  // Executa a sua cópia de arquivo pesada no background
  tools_database_update(task_data, &error);

  if (error != NULL) {
      g_task_return_error(task, error);
  } else {
      g_task_return_boolean(task, TRUE); // Apenas avisa que deu certo
  }
}

static gboolean
atualizar_ui_pos_banco (gpointer user_data) {
  AppTaskData* data = (AppTaskData*)(user_data);
  //GtkWidget *box_content = data->box_content;
  //GtkWidget *widget_antigo;

  // 1. Remove o widget antigo com segurança
  //widget_antigo = gtk_widget_get_first_child(box_content);
  //if (widget_antigo != NULL) {
  //    gtk_widget_unparent(widget_antigo);
  //}

  // 2. Cria e adiciona o novo label com segurança na Main Thread isolada
  //GtkWidget *label = gtk_label_new ("Página Inicial - Colocar Modais com Promessas, Devocionais,\nPlanos de Leitura e Curiosidades... podemos até inserir Quiz...");
  //gtk_box_append(GTK_BOX(box_content), label);

  if (BIBLE_WINDOW(data->janela_principal) == NULL)
    g_print ("janela vazia\n");

  bible_window_reload (data->janela_principal);

  // Retorna FALSE para que o g_idle_add execute apenas UMA vez
  return G_SOURCE_REMOVE;
}

// 2. Esta função roda na THREAD PRINCIPAL quando a cópia termina
static void
on_database_update_finished (GObject      *source_object,
                             GAsyncResult *res,
                             gpointer      user_data) {
  GError *error = NULL;
  GTask *task = G_TASK(res);
  //guint pulse_id;
  AppTaskData *data = (AppTaskData *)user_data;

  g_task_propagate_boolean(task, &error);

  // Interrompe a animação "pulse" removendo o ID de animação salvo na barra
  //pulse_id = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(data->progress_bar), "pulse-id"));
  //if (pulse_id > 0) {
  //    g_source_remove(pulse_id);
  //}

  if (error != NULL) {
      g_printerr("Erro ao inicializar banco: %s\n", error->message);
      g_error_free(error);

      // Exemplo: Define a barra como cheia com cor de erro ou oculta
      gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(data->progress_bar), 0.0);
  } else {
    BibleApplication *app = BIBLE_APPLICATION (g_application_get_default ());
    // g_message ("Banco atualizado com sucesso!");

    // Define a barra em 100% e esconde
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(data->progress_bar), 1.0);
    gtk_widget_set_visible(data->progress_bar, FALSE);

    // -> CONTINUE AQUI: Liberar a UI do aplicativo para o usuário ler a Bíblia

    g_main_context_invoke (NULL, atualizar_ui_pos_banco, data);

    bible_application_set_update (app, FALSE);
  }

  // Limpa a estrutura da memória
  // g_free(data);
}

// 3. Função disparadora que você chama na sua função principal do GTK
void
tools_database_progress (BibleWindow *window, GtkWidget *barra_de_progresso, GtkWidget *box_content) {
  // Configura a estrutura de dados para passar entre as threads
  BibleApplication *app = BIBLE_APPLICATION (g_application_get_default ());
  //guint pulse_id;
  GTask *task;
  AppTaskData *data;

  if (bible_application_get_update(app)){
    return;
  }

  data = g_new0(AppTaskData, 1);
  data->janela_principal = window;
  data->progress_bar = barra_de_progresso;
  data->box_content = box_content;

  // Coloca a barra em modo "pulse" (efeito infinito de carregamento)
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(barra_de_progresso), 0.0);
  gtk_widget_set_visible(barra_de_progresso, TRUE);

  // Registra a animação da barra para rodar a cada 100ms na Thread Principal (UI)
  //pulse_id = g_timeout_add(100, animar_barra_progresso, barra_de_progresso);
  // Guarda o ID temporariamente no próprio widget para sabermos como pará-lo depois
  //g_object_set_data(G_OBJECT(barra_de_progresso), "pulse-id", GUINT_TO_POINTER(pulse_id));

  bible_application_set_update (app, TRUE);

  // Inicia a GTask (passando os dados como user_data)
  task = g_task_new(NULL, NULL, on_database_update_finished, data);
  g_task_set_task_data(task, data, (GDestroyNotify)g_free);
  g_task_run_in_thread(task, database_update_thread_func);
  g_object_unref(task);
}

void
tools_database_open_connection (GOrmContext *context){
  GOrmDatabase *database;
  g_return_if_fail (context != NULL);

  database = g_orm_database_new (G_ORM_DATABASE_PROVIDER_SQLITE,
                                 g_build_filename(g_get_user_data_dir(), "bible", NULL), "","","" );

  g_orm_database_set_db_name (database, APPLICATION_ID);
  g_orm_context_add_database (context, database);
  if (g_file_test(tools_database_get_caminho_db_final(), G_FILE_TEST_EXISTS)) {
    g_orm_context_add_conn(context, g_orm_database_connection_open (database, NULL));
  }
}

static gint
compare_version_strings (const gchar *v1, const gchar *v2) {
  gchar **tokens1 = g_strsplit (v1, ".", -1);
  gchar **tokens2 = g_strsplit (v2, ".", -1);
  gint result = 0;
  guint i = 0;

  while (tokens1[i] != NULL || tokens2[i] != NULL) {
    gint n1 = (tokens1[i] != NULL) ? g_ascii_strtoll (tokens1[i], NULL, 10) : 0;
    gint n2 = (tokens2[i] != NULL) ? g_ascii_strtoll (tokens2[i], NULL, 10) : 0;

    if (n1 < n2) {
      result = -1;
      break;
    } else if (n1 > n2) {
      result = 1;
      break;
    }
    i++;
  }

  g_strfreev (tokens1);
  g_strfreev (tokens2);
  return result;
}

static gboolean
_execute_migration_node_sqls (GdaConnection *connection,
                              xmlNodePtr     migration_node,
                              const gchar   *version,
                              const gchar   *source_label,
                              GError       **error)
{
  xmlNodePtr sql_node;

  for (sql_node = migration_node->children; sql_node != NULL; sql_node = sql_node->next)
    {
      if (sql_node->type == XML_ELEMENT_NODE && g_strcmp0 ((const char *)sql_node->name, "sql") == 0)
        {
          xmlChar *sql_content = xmlNodeGetContent (sql_node);
          if (sql_content != NULL)
            {
              g_message ("Executando Migration [%s] (%s): %s",
                         version, source_label, (const char *)sql_content);

              gda_connection_execute_non_select_command (connection, (const char *)sql_content, error);
              xmlFree (sql_content);

              if (error != NULL && *error != NULL)
                return FALSE;
            }
        }
    }

  return TRUE;
}

/* Executa todas as tags <sql> de uma versão exata dentro de um arquivo migrations.xml */
gboolean
tools_database_run_xml_migration_version (const gchar   *xml_path,
                                          const gchar   *target_version,
                                          GOrmContext   *context,
                                          GError       **error)
{
  xmlDocPtr doc;
  xmlNodePtr root_element;
  xmlNodePtr migration_node;

  GdaConnection *connection;

  g_return_val_if_fail (context != NULL, FALSE);
  g_return_val_if_fail (xml_path != NULL, FALSE);
  g_return_val_if_fail (target_version != NULL, FALSE);

  connection = g_orm_context_get_conn (context);
  g_return_val_if_fail (connection != NULL, FALSE);

  if (!g_file_test (xml_path, G_FILE_TEST_EXISTS))
    return TRUE; /* Se o plugin não tiver migrations.xml, não é erro */

  doc = xmlReadFile (xml_path, NULL, 0);
  if (doc == NULL) {
    g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
                 "Não foi possível abrir o XML de migrações em: %s", xml_path);
    return FALSE;
  }

  root_element = xmlDocGetRootElement (doc);
  if (root_element == NULL) {
    xmlFreeDoc (doc);
    return TRUE;
  }

  for (migration_node = root_element->children; migration_node != NULL; migration_node = migration_node->next) {
    if (migration_node->type == XML_ELEMENT_NODE && g_strcmp0 ((const char *)migration_node->name, "migration") == 0) {
      xmlChar *ver_attr = xmlGetProp (migration_node, (const xmlChar *)"version");

      if (ver_attr != NULL) {
        gboolean is_target = (g_strcmp0 ((const char *)ver_attr, target_version) == 0);
        xmlFree (ver_attr);

        if (is_target) {
          if (!_execute_migration_node_sqls (connection, migration_node, target_version, xml_path, error)) {
            xmlFreeDoc (doc);
            return FALSE;
          }
        }
      }
    }
  }

  xmlFreeDoc (doc);
  return TRUE;
}

typedef struct {
  GOrmContext *context;
  const gchar *version;
  GMutex       mutex;
  GCond        cond;
  gboolean     done;
} PluginMigrationSyncData;

static gboolean
run_plugins_migration_on_main_thread (gpointer user_data)
{
  PluginMigrationSyncData *sync = user_data;
  GApplication *default_app = g_application_get_default ();

  if (BIBLE_IS_APPLICATION (default_app))
  {
    GListModel *plugins_model = bible_application_get_plugins_model (BIBLE_APPLICATION (default_app));

    if (plugins_model != NULL) {
      guint n_items = g_list_model_get_n_items (plugins_model);

      for (guint i = 0; i < n_items; i++) {
        g_autoptr (BibleModulePlugin) plugin = g_list_model_get_item (plugins_model, i);

        if (BIBLE_IS_MODULE_PLUGIN (plugin)) {
          bible_module_plugin_set_context (plugin, sync->context);
          bible_module_plugin_actions_migrations (plugin, sync->version);
        }
      }
    }
  }

  /* Sinaliza para a thread de banco de dados que a execução terminou */
  g_mutex_lock (&sync->mutex);
  sync->done = TRUE;
  g_cond_signal (&sync->cond);
  g_mutex_unlock (&sync->mutex);

  return G_SOURCE_REMOVE;
}

/* Helper para disparar a migração de uma versão em todos os plugins ativos */
static void
notify_plugins_migration (GOrmContext *context, const gchar *version)
{
  PluginMigrationSyncData sync = {
    .context = context,
    .version = version,
    .done = FALSE
  };

  /* Se já estiver na thread principal, executa diretamente sem deadlock */
  if (g_main_context_is_owner (g_main_context_default ())) {
    run_plugins_migration_on_main_thread (&sync);
    return;
  }

  g_mutex_init (&sync.mutex);
  g_cond_init (&sync.cond);

  /* Agenda a execução na Thread Principal */
  g_main_context_invoke (NULL, run_plugins_migration_on_main_thread, &sync);

  /* Bloqueia apenas a thread de background até a Thread Principal concluir */
  g_mutex_lock (&sync.mutex);
  while (!sync.done)
    g_cond_wait (&sync.cond, &sync.mutex);
  g_mutex_unlock (&sync.mutex);

  g_cond_clear (&sync.cond);
  g_mutex_clear (&sync.mutex);
}

static void
tools_database_migrations (void)
{
  GError *error = NULL;
  GdaDataModel *model;
  xmlDocPtr doc;
  gchar *current_db_version = NULL;
  GOrmContext *context = tools_context_get_default ();
  GdaConnection *connection;
  g_autofree gchar *xml_migrations_path = NULL;

  xmlNodePtr root_element;
  xmlNodePtr migration_node = NULL;
  gchar *last_executed_version = NULL;

  g_return_if_fail (context != NULL);

  connection = g_orm_context_get_conn (context);
  xml_migrations_path = g_build_filename (APPLICATION_DATADIR, "data", "migrations.xml", NULL);

  if (!connection) {
    connection = g_orm_database_connection_open (g_orm_context_get_database (context), NULL);
    g_orm_context_add_conn (context, connection);
  }

  model = gda_connection_execute_select_command (connection,
    "SELECT version FROM android_metadata LIMIT 1;", &error);

  if (error != NULL) {
    g_warning ("Erro ao buscar versão no banco: %s", error->message);
    g_clear_error (&error);
    return;
  }

  if (gda_data_model_get_n_rows (model) > 0) {
    const GValue *value = gda_data_model_get_value_at (model, 0, 0, NULL);
    current_db_version = g_strdup (g_value_get_string (value));
  } else {
    current_db_version = g_strdup ("0.0.0");
  }
  g_object_unref (model);

  g_message ("Versão Atual do DB: %s | Versão do App: %s", current_db_version, PACKAGE_VERSION);

  if (g_strcmp0 (current_db_version, PACKAGE_VERSION) == 0) {
    g_message ("Banco de dados já está atualizado.");
    g_free (current_db_version);
    return;
  }

  doc = xmlReadFile (xml_migrations_path, NULL, 0);
  if (doc == NULL) {
    g_warning ("Não foi possível abrir o XML de migrações em: %s", xml_migrations_path);
    g_free (current_db_version);
    return;
  }

  root_element = xmlDocGetRootElement (doc);
  last_executed_version = g_strdup (current_db_version);

  gda_connection_begin_transaction (connection, "migration_tx", GDA_TRANSACTION_ISOLATION_UNKNOWN, NULL);

  for (migration_node = root_element->children; migration_node != NULL; migration_node = migration_node->next) {
    if (migration_node->type == XML_ELEMENT_NODE && g_strcmp0 ((const char *)migration_node->name, "migration") == 0) {
      xmlChar *ver_attr = xmlGetProp (migration_node, (const xmlChar *)"version");

      if (ver_attr != NULL) {
        g_autofree gchar *mig_version = g_strdup ((const char *)ver_attr);
        xmlFree (ver_attr);

        if (compare_version_strings (mig_version, current_db_version) > 0 &&
            compare_version_strings (mig_version, PACKAGE_VERSION) <= 0) {

          /* 1. Executa a migração do Core para esta versão */
          if (!_execute_migration_node_sqls (connection, migration_node, mig_version, "core", &error)) {
            g_warning ("Falha ao rodar SQL do core na versão %s: %s", mig_version, error->message);
            g_clear_error (&error);
            gda_connection_rollback_transaction (connection, "migration_tx", NULL);
            g_free (last_executed_version);
            g_free (current_db_version);
            xmlFreeDoc (doc);
            return;
          }

          /* 2. Notifica todos os plugins para rodarem a mesma versão */
          notify_plugins_migration (context, mig_version);

          g_free (last_executed_version);
          last_executed_version = g_strdup (mig_version);
        }
      }
    }
  }

  if (g_strcmp0 (last_executed_version, current_db_version) != 0) {
    g_autofree gchar *update_meta_sql = g_strdup_printf ("UPDATE android_metadata SET version = '%s';", last_executed_version);
    gda_connection_execute_non_select_command (connection, update_meta_sql, NULL);
    gda_connection_commit_transaction (connection, "migration_tx", NULL);
  } else if (g_strcmp0 (current_db_version, PACKAGE_VERSION) != 0) {
    g_autofree gchar *update_meta_sql = g_strdup_printf ("UPDATE android_metadata SET version = '%s';", PACKAGE_VERSION);
    gda_connection_execute_non_select_command (connection, update_meta_sql, NULL);
    gda_connection_commit_transaction (connection, "migration_tx", NULL);
    g_message ("Metadados atualizados para a versão vazia: %s", PACKAGE_VERSION);
  } else {
    gda_connection_rollback_transaction (connection, "migration_tx", NULL);
  }

  g_free (current_db_version);
  g_free (last_executed_version);
  xmlFreeDoc (doc);
}

typedef struct {
  GtkWidget *progress_bar;
  gdouble    fraction;
} ProgressUpdateData;

static gboolean
_set_progress_on_main_thread (gpointer user_data)
{
  ProgressUpdateData *p_data = user_data;

  if (GTK_IS_PROGRESS_BAR (p_data->progress_bar))
    gtk_progress_bar_set_fraction (GTK_PROGRESS_BAR (p_data->progress_bar), p_data->fraction);

  g_object_unref (p_data->progress_bar);
  g_free (p_data);

  return G_SOURCE_REMOVE;
}

static void
update_progress_safe (GtkWidget *progress_bar, gdouble fraction)
{
  ProgressUpdateData *p_data;
  if (progress_bar == NULL)
    return;

  /* Se já estiver na thread principal, atualiza direto */
  if (g_main_context_is_owner (g_main_context_default ())) {
    gtk_progress_bar_set_fraction (GTK_PROGRESS_BAR (progress_bar), fraction);
    return;
  }

  p_data = g_new0 (ProgressUpdateData, 1);
  p_data->progress_bar = g_object_ref (progress_bar);
  p_data->fraction = fraction;

  g_main_context_invoke (NULL, _set_progress_on_main_thread, p_data);
}
