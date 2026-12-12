/* bible-dialog-tags.c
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

#include "bible-dialog-tags.h"

#include "../models/bibleTag.h"
#include "../models/biblePromises.h"

#include "../tools/tools_locale.h"
#include "../tools/tools_context.h"

#include <libgda/libgda.h>

struct _BibleDialogTags
{
  AdwDialog parent_instance;

  /* Widgets vinculados ao XML */
  AdwNavigationView *nav_view;
  GtkSearchEntry    *search;
  GtkListBox        *list_results;
  GtkScrolledWindow *result_search;
  AdwEntryRow       *entry_text;

  /* Controle de Paginação */
  guint64         current_page;
  gchar          *current_text;
  gboolean        is_loading;

  Promises        *promise;
};

G_DEFINE_TYPE (BibleDialogTags, bible_dialog_tags, ADW_TYPE_DIALOG)

static void _fetch_and_append_results (BibleDialogTags *self);

static void
on_row_activated_cb (GtkListBox *box, GtkListBoxRow *row, gpointer user_data)
{
  BibleDialogTags *self = BIBLE_DIALOG_TAGS (user_data);

  const gchar *tag_pk_str = gtk_widget_get_name (GTK_WIDGET (row));
  int tag_id = atoi (tag_pk_str);

  int promise_id = bible_promises_get_id (self->promise);

  if (tag_id && promise_id) {
    GError *error = NULL;
    gchar *update_meta_sql = g_strdup_printf ("INSERT INTO m2m_promises_tags (promise_id, tag_id) VALUES (%d, %d);", promise_id, tag_id);

    gda_connection_execute_non_select_command (g_orm_context_get_conn (tools_context_get_default()), update_meta_sql, &error);
    g_free (update_meta_sql);

    if (error != NULL) {
      g_warning ("WARNING: %s", error->message);
      g_error_free (error);
      return;
    }

    adw_dialog_force_close (ADW_DIALOG (self));
  }
}

static void
_on_scroll_changed (GtkAdjustment *adjustment, gpointer user_data)
{
  BibleDialogTags *self = BIBLE_DIALOG_TAGS (user_data);

  double value;
  double page_size;
  double upper;

  // Se já estiver carregando ou não houver texto, ignora
  if (self->is_loading )// || self->current_text == NULL || strlen (self->current_text) == 0
    return;

  value = gtk_adjustment_get_value (adjustment);
  page_size = gtk_adjustment_get_page_size (adjustment);
  upper = gtk_adjustment_get_upper (adjustment);

  // Dispara o carregamento quando o usuário rolar até 90% do final da lista
  if (value + page_size >= upper - (page_size * 0.1)) {
    self->current_page++;
    _fetch_and_append_results (self);
  }
}

static void
_on_search_changed (GtkSearchEntry *entry, gpointer user_data)
{
  BibleDialogTags *self = BIBLE_DIALOG_TAGS (user_data);
  const gchar *text = gtk_editable_get_text (GTK_EDITABLE (entry));
  GtkWidget *child;

  // 1. Limpa os resultados anteriores do GtkListBox
  while ((child = gtk_widget_get_first_child (GTK_WIDGET (self->list_results))) != NULL) {
    gtk_list_box_remove (self->list_results, child);
  }

  // 2. Se o campo estiver vazio, reseta os estados e volta para a grade padrão
  if (text == NULL || strlen (text) == 0) {
    g_free (self->current_text);
    self->current_text = NULL;
    self->current_page = 1;
    self->is_loading = FALSE;
    // FIXME Navigation list gtk_stack_set_visible_child_name (self->view_stack, "default_view");
    _fetch_and_append_results (self);
    return;
  }

  // 3. Atualiza o estado para uma nova pesquisa (Página 1)
  g_free (self->current_text);
  self->current_text = g_strdup (text);
  self->current_page = 1;

  // Altera o Stack para exibir a tela de listagem de resultados
  //FIXME Navigation list gtk_stack_set_visible_child_name (self->view_stack, "search_view");

  // Executa a busca inicial
  _fetch_and_append_results (self);
}

/* Callback para o botão Fechar */
static void
on_btn_close_clicked_cb (GtkButton       *btn,
                         BibleDialogTags *self)
{
  g_return_if_fail (BIBLE_IS_DIALOG_TAGS (self));

  /* Fecha o diálogo AdwDialog */
  adw_dialog_close (ADW_DIALOG (self));
}

/* Callback para o botão Adicionar */
static void
on_btn_add_clicked_cb (GtkButton       *btn,
                       BibleDialogTags *self)
{
  AdwNavigationPage *page;
  g_return_if_fail (BIBLE_IS_DIALOG_TAGS (self));

  /* Obtém a página de formulário pelo ID/Tag do XML */
  page = adw_navigation_view_find_page (self->nav_view, "form");

  if (page != NULL) {
    /* Limpa o campo de texto antes de exibir */
    gtk_editable_set_text (GTK_EDITABLE (self->entry_text), "");

    /* Navega para a tela de cadastro */
    adw_navigation_view_push (self->nav_view, page);
  }
}

/* Callback para o botão Salvar */
static void
on_btn_save_clicked_cb (GtkButton       *btn,
                        BibleDialogTags *self)
{
  const gchar *texto;
  g_autoptr(Tag) tag = NULL;

  g_return_if_fail (BIBLE_IS_DIALOG_TAGS (self));

  texto = gtk_editable_get_text (GTK_EDITABLE (self->entry_text));

  // TODO add banner or toast
  if (texto == NULL || strlen (texto) == 0)
    return;

  tag = bible_tag_new ();
  bible_tag_set_text (tag, texto);
  bible_tag_set_locale (tag, tools_locale_get_default ());

  g_orm_models_save (G_ORM_MODELS(tag), tools_context_get_default());

  _fetch_and_append_results (self);
  /* Após salvar, volta para a listagem principal */
  adw_navigation_view_pop (self->nav_view);
}

/* Callback para o botão Salvar e Adicionar */
static void
on_btn_save_add_clicked_cb (GtkButton       *btn,
                            BibleDialogTags *self)
{
  const gchar *texto;
  g_autoptr(Tag) tag = NULL;
  GdaConnection *connection;
  GOrmContext *context = tools_context_get_default();
  guint tag_id;
  guint promise_id;

  g_return_if_fail (BIBLE_IS_DIALOG_TAGS (self));
  g_return_if_fail (self->promise!=NULL);

  connection = g_orm_context_get_conn (context);

  texto = gtk_editable_get_text (GTK_EDITABLE (self->entry_text));

  if (texto == NULL || strlen (texto) == 0)
    return;

  tag = bible_tag_new ();
  bible_tag_set_text (tag, texto);
  bible_tag_set_locale (tag, tools_locale_get_default ());


  // Iniciar uma transação na Libgda para garantir atomicidade (segurança)
  gda_connection_begin_transaction (connection, "add_tag", GDA_TRANSACTION_ISOLATION_UNKNOWN, NULL);

  g_orm_models_save (G_ORM_MODELS(tag), context);
  g_orm_models_read (G_ORM_MODELS(tag), context);

  tag_id = bible_tag_get_id (tag);
  promise_id = bible_promises_get_id (self->promise);

  if (tag_id && promise_id){
    GError *error = NULL;
    gchar *update_meta_sql = g_strdup_printf ("INSERT INTO m2m_promises_tags (promise_id, tag_id) VALUES (%d, %d);", promise_id, tag_id);
    gda_connection_execute_non_select_command (connection, update_meta_sql, &error);
    g_free (update_meta_sql);

    if (error!=NULL){
      g_warning ("WARNING: %s", error->message);
      gda_connection_rollback_transaction (connection, "add_tag", NULL);
      return;
    }

    // Commit da transação se tudo deu certo
    gda_connection_commit_transaction (connection, "add_tag", NULL);
  }else
    gda_connection_rollback_transaction (connection, "add_tag", NULL);

  /* Insira aqui a lógica de salvar no banco/lista, e apenas limpe o campo */
  // gtk_editable_set_text (GTK_EDITABLE (self->entry_text), "");
  // gtk_widget_grab_focus (GTK_WIDGET (self->entry_text));

  adw_dialog_force_close ( ADW_DIALOG (self) );
}

/* Função chamada ao destruir o objeto para limpar a memória alocada */
static void
bible_dialog_tags_dispose (GObject *object)
{
  BibleDialogTags *self = BIBLE_DIALOG_TAGS (object);

  g_clear_pointer (&self->current_text, g_free);

  if (self->promise)
    g_object_unref (self->promise);

  G_OBJECT_CLASS (bible_dialog_tags_parent_class)->dispose (object);
}

/* Inicialização da Classe (Configura o Template e vincula os IDs) */
static void
bible_dialog_tags_class_init (BibleDialogTagsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = bible_dialog_tags_dispose;

  /* Define o template XML para a classe */
  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-dialog-tags.ui");

  /* Vincula os widgets internos declarados no XML com a struct em C */
  gtk_widget_class_bind_template_child (widget_class, BibleDialogTags, nav_view);
  gtk_widget_class_bind_template_child_full (widget_class, "search_entry", FALSE, G_STRUCT_OFFSET (BibleDialogTags, search));
  gtk_widget_class_bind_template_child (widget_class, BibleDialogTags, list_results);
  gtk_widget_class_bind_template_child (widget_class, BibleDialogTags, result_search);
  gtk_widget_class_bind_template_child (widget_class, BibleDialogTags, entry_text);

  /* Conecta os callbacks dos botões diretamente do XML (usando seus IDs) */
  gtk_widget_class_bind_template_callback (widget_class, on_btn_close_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_btn_add_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_btn_save_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_btn_save_add_clicked_cb);
}

/* Inicialização da Instância (Definição de valores iniciais) */
static void
bible_dialog_tags_init (BibleDialogTags *self)
{
  GtkAdjustment *v_adjust;

  /* Inicializa as variáveis do seu controle de paginação */
  self->current_page = 1;
  self->current_text = NULL;
  self->is_loading = FALSE;

  /* Inicializa o template XML na instância atual */
  gtk_widget_init_template (GTK_WIDGET (self));

  v_adjust = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (self->result_search));
  g_signal_connect (v_adjust, "value-changed", G_CALLBACK (_on_scroll_changed), self);

  g_signal_connect (self->search, "search-changed",
                    G_CALLBACK (_on_search_changed),
                    self);

  g_signal_connect (self->list_results, "row-activated",
                    G_CALLBACK (on_row_activated_cb),
                    self);
}

/* Função pública para criar uma nova instância do diálogo */
BibleDialogTags *
bible_dialog_tags_new (void)
{
  BibleDialogTags *self = g_object_new (BIBLE_TYPE_DIALOG_TAGS, NULL);
  _fetch_and_append_results (self);
  return self;
}

void
bible_dialog_tags_set_promise (BibleDialogTags *self, Promises *promise)
{
  g_return_if_fail (BIBLE_IS_DIALOG_TAGS (self));

  if (self->promise)
    g_object_unref (self->promise);

  if (promise)
    self->promise = g_object_ref(promise);
  else
    self->promise = NULL;
}

static void
_fetch_and_append_results (BibleDialogTags *self)
{
  GOrmContext *context;

  GError *error = NULL;
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GValue locale_value = G_VALUE_INIT;
  GValue vText_value  = G_VALUE_INIT;
  GPtrArray *tags;

  // Carrega o limite definido nas configurações do aplicativo
  GSettings *settings = g_settings_new (APPLICATION_ID);
  gint limit = g_settings_get_int (settings, "search-limit");
  g_object_unref (settings);

  context = tools_context_get_default();

  // Filtro 1: Locale / Idioma padrão
  g_value_init (&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, tools_locale_get_default ());
  query = g_orm_query_filter (query, "locale", "=", &locale_value, NULL);

  // Filtro 2: Texto do Versículo usando LIKE
  if (self->current_text!=NULL){
    gchar *query_str;
    // Prepara a string de busca com curingas
    query_str = g_strconcat ("%", self->current_text, "%", NULL);
    g_value_init (&vText_value, G_TYPE_STRING);
    g_value_set_string (&vText_value, query_str);
    query = g_orm_query_filter (query, "text", "LIKE", &vText_value, NULL);
    g_free (query_str);
    g_value_unset (&vText_value);
  }

  // Configura o limite e a PAGINAÇÃO da libgorm
  g_orm_query_set_limit (query, limit);
  g_orm_query_set_page (query, self->current_page);

  // Executa o filtro de modelos no contexto global
  tags = g_orm_models_filter (BIBLE_TYPE_TAG, query, &error, context);

  g_value_unset (&locale_value);

  if (error) {
    g_warning ("Erro ao executar busca no banco: %s", error->message);
    g_clear_error (&error);
    self->is_loading = FALSE;
    return;
  }

  // Se a página atual veio vazia na paginação, apenas para o carregamento
  if (tags->len == 0) {
    self->is_loading = FALSE;
    return;
  }

  for (guint i = 0; i < tags->len; i++) {
    Tag *tag = BIBLE_TAG (g_ptr_array_index (tags, i));
    g_autofree gchar* tag_pk = NULL;

    GtkWidget *row = adw_action_row_new ();
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);

    tag_pk = g_strdup_printf ("%d", bible_tag_get_id (tag));
    gtk_widget_set_name (row, tag_pk);

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), bible_tag_get_text (tag) );
    //adw_action_row_set_subtitle (ADW_ACTION_ROW (row), bible_verse_get_vText (verse));

    gtk_list_box_append (self->list_results, row);
  }

  // Desbloqueia para permitir novas paginações no scroll
  self->is_loading = FALSE;
  g_ptr_array_unref (tags);
}
