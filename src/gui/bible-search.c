/* bible-search.c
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

#include "bible-search.h"

#include "bible-application.h"
#include "bible-window.h"
#include "bible-verses-carousel.h"

#include "../tools/tools_locale.h"
#include "../tools/database.h"
#include "../tools/tools_context.h"

#include "../models/bibleBook.h"
#include "../models/bibleRefs.h"
#include "../models/bibleVerse.h"

#include <libgorm.h>

struct _BibleSearch
{
  AdwBin parent_instance;

  GtkGridView       *list_books;
  GtkSearchEntry    *search;
  GtkButton         *btn_interlinear;
  GtkStack          *view_stack;
  GtkListBox        *list_results;
  GtkScrolledWindow *result_search;

  /* Controle de Paginação */
  guint64         current_page;
  gchar          *current_text;
  gboolean        is_loading;

  GSettings *settings;
};

G_DEFINE_TYPE (BibleSearch, bible_search, ADW_TYPE_BIN)
#include "bible-interlinear.h"
static void on_btn_interlinear_clicked (GtkButton *b, gpointer d) { open_interlinear_study_window (GTK_WIDGET (b)); }

static void
_list_books_on_grid_view_activate (GtkGridView *widget,
                                   guint        position,
                                   gpointer     user_data);

static void
_callback_verse_open (GtkWidget *widget,
                      gpointer   data);

static void
update_search_view (GSettings *settings, gchar *key, gpointer user_data);
static void
update_search_locale (GSettings *settings, gchar *key, gpointer user_data);

static void _fetch_and_append_results (BibleSearch *self);

static void
_on_scroll_changed (GtkAdjustment *adjustment, gpointer user_data)
{
  BibleSearch *self = BIBLE_SEARCH (user_data);

  double value;
  double page_size;
  double upper;

  // Se já estiver carregando ou não houver texto, ignora
  if (self->is_loading || self->current_text == NULL || strlen (self->current_text) == 0)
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
  BibleSearch *self = BIBLE_SEARCH (user_data);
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
    gtk_stack_set_visible_child_name (self->view_stack, "default_view");
    return;
  }

  // 3. Atualiza o estado para uma nova pesquisa (Página 1)
  g_free (self->current_text);
  self->current_text = g_strdup (text);
  self->current_page = 1;

  // Altera o Stack para exibir a tela de listagem de resultados
  gtk_stack_set_visible_child_name (self->view_stack, "search_view");

  // Executa a busca inicial
  _fetch_and_append_results (self);
}

static void
_fetch_and_append_results (BibleSearch *self)
{
  GOrmContext *context;

  GError *error = NULL;
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GValue locale_value = G_VALUE_INIT;
  GValue vText_value  = G_VALUE_INIT;
  GPtrArray *verses;
  guint version_id;

  gchar *query_str;
  BibleWindow *win;

  // Carrega o limite definido nas configurações do aplicativo
  GSettings *settings = g_settings_new (APPLICATION_ID);
  gint limit = g_settings_get_int (settings, "search-limit");
  g_object_unref (settings);

  context = bible_application_get_context (BIBLE_APPLICATION (g_application_get_default ()));
  self->is_loading = TRUE;

  // Prepara a string de busca com curingas
  query_str = g_strconcat ("%", self->current_text, "%", NULL);

  // Filtro 1: Locale / Idioma padrão
  version_id = tools_locale_get_version_default_or_ramdom ();
  if (version_id<=0){
    g_autofree gchar *locale = tools_locale_get_default ();
    g_value_init(&locale_value, G_TYPE_STRING);
    g_value_set_string (&locale_value, locale);
    query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);
  } else {
    g_value_init(&locale_value, G_TYPE_INT);
    g_value_set_int (&locale_value, version_id);
    query = g_orm_query_filter (query, "version_id","=", &locale_value, NULL);
  }

  // Filtro 2: Texto do Versículo usando LIKE
  g_value_init (&vText_value, G_TYPE_STRING);
  g_value_set_string (&vText_value, query_str);
  query = g_orm_query_filter (query, "vText", "LIKE", &vText_value, NULL);

  // Configura o limite e a PAGINAÇÃO da libgorm
  g_orm_query_set_limit (query, limit);
  g_orm_query_set_page (query, self->current_page);

  // Executa o filtro de modelos no contexto global
  verses = g_orm_models_filter (BIBLE_TYPE_VERSE, query, &error, context);

  g_value_unset (&locale_value);
  g_value_unset (&vText_value);
  g_free (query_str);

  if (error) {
    g_warning ("Erro ao executar busca no banco: %s", error->message);
    g_clear_error (&error);
    self->is_loading = FALSE;
    return;
  }

  // Se a página atual veio vazia na paginação, apenas para o carregamento
  if (verses->len == 0) {
    self->is_loading = FALSE;
    return;
  }

  // Obter a janela raiz para passar às callbacks
  win = BIBLE_WINDOW (gtk_widget_get_root (GTK_WIDGET (self)));

  // 4. Anexa os novos itens no ListBox (Preserva o que já estava lá)
  for (guint i = 0; i < verses->len; i++) {
    gchar *title_text;
    Verse *verse = BIBLE_VERSE (g_ptr_array_index (verses, i));
    Book *book = bible_verse_get_book (verse, context, &error);

    GtkWidget *row = adw_action_row_new ();
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);

    title_text = g_strdup_printf ("%s %d:%d",
                                         bible_book_get_bName (book),
                                         bible_verse_get_cNumber (verse),
                                         bible_verse_get_vNumber (verse));

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title_text);
    adw_action_row_set_subtitle (ADW_ACTION_ROW (row), bible_verse_get_vText (verse));
    g_free (title_text);

    if (win) {
      GHashTable *ctx = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_object_unref);
      g_hash_table_insert (ctx, g_strdup ("win"), win);
      g_hash_table_insert (ctx, g_strdup ("refs"),
                           bible_refs_new_with_data (bible_verse_get_bNumber (verse),
                                                     bible_verse_get_cNumber (verse),
                                                     context, &error));

      if (error) {
        g_message ("%s", error->message);
        g_clear_error (&error);
      }

      g_hash_table_insert (ctx, g_strdup ("book"), book);
      g_hash_table_insert (ctx, g_strdup ("verse"), verse);

      g_signal_connect (row, "activated", G_CALLBACK (_callback_verse_open), ctx);
    }

    gtk_list_box_append (self->list_results, row);
  }

  // Desbloqueia para permitir novas paginações no scroll
  self->is_loading = FALSE;
}

static void
bible_search_finalize (GObject *object)
{
  BibleSearch *self = BIBLE_SEARCH (object);

  // Libera a string segura do termo atual guardado na instância
  g_clear_pointer (&self->current_text, g_free);

  g_object_unref (self->settings);

  G_OBJECT_CLASS (bible_search_parent_class)->finalize (object);
}

static void
bible_search_class_init (BibleSearchClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = bible_search_finalize;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-search.ui");
  gtk_widget_class_bind_template_child (widget_class, BibleSearch, search);
  gtk_widget_class_bind_template_child (widget_class, BibleSearch, btn_interlinear);
  gtk_widget_class_bind_template_child (widget_class, BibleSearch, list_books);
  gtk_widget_class_bind_template_child (widget_class, BibleSearch, view_stack);
  gtk_widget_class_bind_template_child (widget_class, BibleSearch, list_results);
  gtk_widget_class_bind_template_child (widget_class, BibleSearch, result_search);

  //gtk_widget_class_install_action (widget_class, "bible.add-tag", NULL, (GtkWidgetActionActivateFunc) add_tag);
}

static void
bible_search_init (BibleSearch *self)
{
  GtkAdjustment *v_adjust;
  gtk_widget_init_template (GTK_WIDGET (self));
  g_signal_connect (self->btn_interlinear, "clicked", G_CALLBACK (on_btn_interlinear_clicked), self);

  self->settings = g_settings_new (APPLICATION_ID);

  // Inicializa o controle de paginação
  self->current_page = 1;
  self->current_text = NULL;
  self->is_loading = FALSE;

  gtk_widget_remove_css_class (GTK_WIDGET (self->list_books), "view");

  v_adjust = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (self->result_search));
  g_signal_connect (v_adjust, "value-changed", G_CALLBACK (_on_scroll_changed), self);

  g_signal_connect (self->list_books, "activate",
                    G_CALLBACK (_list_books_on_grid_view_activate),
                    (gpointer)(self));

  g_signal_connect (self->search, "search-changed",
                    G_CALLBACK (_on_search_changed),
                    self);

  g_signal_connect (self->settings, "changed::search-view", G_CALLBACK (update_search_view), self);
  g_signal_connect (self->settings, "changed::locale", G_CALLBACK (update_search_locale), self);
  g_signal_connect (self->settings, "changed::locale-version", G_CALLBACK (update_search_locale), self);
}


static void
_list_books_on_grid_view_activate (GtkGridView *widget,
                                   guint        position,
                                   gpointer     user_data)
{
  // Se precisar pegar o objeto correspondente no modelo de dados:
  GListModel *model = G_LIST_MODEL (gtk_grid_view_get_model (widget));
  BibleWindow *win;// = BIBLE_WINDOW (user_data);
  gchar *tags;
  // AdwNavigationPage *page;
  // (Caso use GtkSingleSelection ou similar, obtenha o modelo interno primeiro)

  Book *item = g_list_model_get_item (model, position);
  // Faça o que precisar com o 'item'...
  // item->callback (NULL, user_data);

  win = BIBLE_WINDOW( gtk_widget_get_root (GTK_WIDGET(user_data)) );

  tags = g_strdup_printf ("book-%d",bible_book_get_bNumber(item) );
  if (adw_navigation_view_find_page (bible_window_get_nav_view (win), tags)==NULL){
    // 1. Criar os elementos internos que ficarão dentro da página
    AdwNavigationPage *book_page;
    GtkWidget *scrolled;
    GtkWidget *flowbox;
    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
    guint bNumber = bible_book_get_bNumber(item);

    GValue bNumber_value = G_VALUE_INIT;

    GOrmQuery *query = g_orm_query_new ();
    GPtrArray *res;

    GError *error = NULL;

    // Adiciona uma HeaderBar (barra de título). O Libadwaita usará o título
    // da AdwNavigationPage automaticamente nesta barra.
    GtkWidget *header_bar = adw_header_bar_new ();
    adw_header_bar_set_show_end_title_buttons (ADW_HEADER_BAR (header_bar), FALSE);
    gtk_box_append (GTK_BOX (box), header_bar);

    g_value_init(&bNumber_value, G_TYPE_INT);
    g_value_set_int(&bNumber_value, bNumber);
    query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

    res = g_orm_models_filter (BIBLE_TYPE_REFS, query, &error, bible_window_get_context (win) );

    if (error){
      g_warning ("ALERTA FILTER: %s", error->message);
    }

    // Conteúdo fictício da página
    //GtkWidget *label = gtk_label_new ("Versiculos");
    //gtk_widget_set_vexpand (label, TRUE); // Centraliza verticalmente
    //gtk_box_append (GTK_BOX (box), label);

    scrolled = gtk_scrolled_window_new ();
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand (scrolled, TRUE);

    flowbox = gtk_flow_box_new ();
    gtk_flow_box_set_max_children_per_line (GTK_FLOW_BOX (flowbox), 16);
    gtk_widget_set_valign (flowbox, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (box), scrolled);
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), flowbox);

    for (guint i=0;i < res->len;i++){
      GHashTable *context;
      Refs *refs = BIBLE_REFS(g_ptr_array_index (res, i));
      GtkWidget *button = gtk_button_new_with_label (g_strdup_printf ("%d\n", bible_refs_get_cNumber (refs)));

      gtk_flow_box_insert (GTK_FLOW_BOX (flowbox), button, -1);

      context = g_hash_table_new_full(g_str_hash,
                                        g_str_equal,
                                        g_free, g_object_unref);
      g_hash_table_insert (context, g_strdup("win"), win);
      g_hash_table_insert (context, g_strdup("refs"), refs);
      g_hash_table_insert (context, g_strdup("book"), item);

      g_signal_connect (button, "clicked", G_CALLBACK (_callback_verse_open), context);

    }

    /* Add New Page in Navigation */
    book_page = adw_navigation_page_new (box, bible_book_get_bName (item));
    adw_navigation_page_set_tag (book_page, tags);
    adw_navigation_view_add (bible_window_get_nav_view(win), book_page);

    g_value_unset(&bNumber_value);
  }

  adw_navigation_view_push_by_tag (bible_window_get_nav_view(win), tags);

#ifdef DEBUG
  g_print ("Item ativado via duplo clique! Posição: %u - %s\n", position, bible_book_get_bName (item));
#endif

  g_object_unref (item);
}

static void
_callback_verse_open (GtkWidget *widget,
                      gpointer   data)
{
  GHashTable *context = data;
  Refs *refs = BIBLE_REFS(g_hash_table_lookup (context, "refs"));
  BibleWindow *win = BIBLE_WINDOW (g_hash_table_lookup (context, "win"));
  Book *book = BIBLE_BOOK (g_hash_table_lookup (context, "book"));
  Verse *verse = BIBLE_VERSE (g_hash_table_lookup (context, "verse"));

  if (verse)
    bible_window_open_verses (win, book, bible_refs_get_cNumber (refs), bible_verse_get_vNumber (verse) );
  else
    bible_window_open_verses (win, book, bible_refs_get_cNumber (refs), 0);
}

static void
update_search_view (GSettings *settings, gchar *key, gpointer user_data) {
  gchar *search_view  = g_settings_get_string (settings, "search-view");

  BibleSearch *search = BIBLE_SEARCH (user_data);

  if (g_strcmp0 (search_view, "list") == 0) {
      gtk_grid_view_set_max_columns (GTK_GRID_VIEW (search->list_books), 1);
  } else {
      gtk_grid_view_set_max_columns (GTK_GRID_VIEW (search->list_books), 6);
  }

  gtk_grid_view_set_factory (search->list_books, bible_book_list_get_factory( g_strdup (search_view) ));
  g_free (search_view);
}

static void
update_search_locale (GSettings *settings, gchar *key, gpointer user_data) {
  g_autoptr(GOrmQuery) query = g_orm_query_new ();
  gchar *locale  = g_settings_get_string (settings, "locale");
  GError *error = NULL;

  BibleSearch *search = BIBLE_SEARCH (user_data);
  GValue locale_value = G_VALUE_INIT;

  // TODO verify unref objects...
  GPtrArray *refs;

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, locale);
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);

  refs = g_orm_models_filter (BIBLE_TYPE_BOOK, query, &error, tools_context_get_default());

  bible_search_set_model ( search, bible_book_get_objects (refs) );

  g_value_unset(&locale_value);
  g_free (locale);
}

void
bible_search_set_terms (BibleSearch *self, const gchar* terms)
{
  g_return_if_fail (self!=NULL);

  gtk_editable_set_text ( GTK_EDITABLE (self->search), terms );
}

void
bible_search_update_factory (BibleSearch *self)
{
  update_search_view (g_settings_new(APPLICATION_ID), NULL, self);
}

void
bible_search_set_model (BibleSearch *self, GListStore *store)
{
  g_return_if_fail (self != NULL);

  if (store != NULL) {
    GSettings *tmp_s = g_settings_new ("org.temple.Bible");
    gint active_ver = g_settings_get_int (tmp_s, "locale-version");
    g_object_unref (tmp_s);

    gint min_b = 1, max_b = 66;
    if (active_ver > 0) {
      g_autofree gchar *db_file = tools_database_get_caminho_db_final ();
      g_autofree gchar *sql_cmd = g_strdup_printf (
        "sqlite3 \"%s\" \"SELECT COALESCE(MIN(bNumber),1), COALESCE(MAX(bNumber),66) FROM bible WHERE version_id=%d;\"",
        db_file, active_ver
      );
      g_autofree gchar *out = NULL;
      if (g_spawn_command_line_sync (sql_cmd, &out, NULL, NULL, NULL) && out != NULL) {
        gchar **parts = g_strsplit (g_strstrip (out), "|", 2);
        if (parts[0] && parts[1]) {
          gint qmin = atoi (parts[0]);
          gint qmax = atoi (parts[1]);
          if (qmax >= qmin && qmax > 0) {
            min_b = qmin;
            max_b = qmax;
          }
        }
        g_strfreev (parts);
      }
    }

    guint n = g_list_model_get_n_items (G_LIST_MODEL (store));
    for (gint i = (gint)n - 1; i >= 0; i--) {
      g_autoptr(Book) bk = g_list_model_get_item (G_LIST_MODEL (store), (guint)i);
      if (bk != NULL) {
        guint bn = bible_book_get_bNumber (bk);
        if ((gint)bn < min_b || (gint)bn > max_b) {
          g_list_store_remove (store, (guint)i);
        }
      }
    }
  }

  gtk_grid_view_set_model (self->list_books,
                           GTK_SELECTION_MODEL (gtk_single_selection_new (G_LIST_MODEL (store))));
}
