/* bible-history.c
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

#include "bible-history.h"

#include "bible-application.h"
#include "bible-window.h"
#include "bible-dialog-notes.h"

#include "../tools/tools_locale.h"
#include "../tools/tools_context.h"

#include "../models/bibleAuthorNote.h"
#include "../models/bibleVerse.h"

#include <libgorm.h>

struct _BibleHistory
{
  AdwBin parent_instance;

  AdwNavigationView     *nav_view;
  GtkButton             *btn_marks;
  GtkButton             *btn_notes;

  /* Notes */
  GtkListBox            *notes_list_results;
  guint64               notes_current_page;
  gboolean              notes_is_loading;
  GtkAdjustment         *notes_adj;

  /* Marks */
  GtkListBox            *marks_list_results;
  guint64               marks_current_page;
  gboolean              marks_is_loading;
  GtkAdjustment         *marks_adj;

  GPtrArray             *verses;
};

G_DEFINE_TYPE (BibleHistory, bible_history, ADW_TYPE_BIN)

static void on_btn_marks_clicked (GtkButton *btn, gpointer user_data);
static void on_btn_notes_clicked (GtkButton *btn, gpointer user_data);

static void _fetch_and_append_results_marks (BibleHistory *self);
static void _fetch_and_append_results_notes (BibleHistory *self);

static void _on_scroll_changed_marks (GtkAdjustment *adjustment, gpointer user_data);
static void _on_scroll_changed_notes (GtkAdjustment *adjustment, gpointer user_data);

static void _callback_verse_open (GtkWidget *widget, gpointer   data);
static void _callback_notes_open (GtkWidget *widget, gpointer   data);

static void _clear_list_box (BibleHistory *self);
#include "bible-notes-postit.h"
static GtkFlowBox *notes_postit_board = NULL;
static AdwTabView *notes_tab_view = NULL;
static AdwTabBar  *notes_tab_bar  = NULL;

static guint count_total_notes_for_locale (const gchar *locale) {
  GdaDataModel *m = NULL;
  GError *err = NULL;
  g_autofree gchar *sql = g_strdup_printf ("SELECT COUNT(*) FROM bibleNote WHERE locale='%s';", locale);
  guint total = 0;
  m = gda_connection_execute_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
  if (m && gda_data_model_get_n_rows (m) > 0) {
    const GValue *v = gda_data_model_get_value_at (m, 0, 0, &err);
    if (v && G_VALUE_HOLDS_INT (v)) total = (guint) g_value_get_int (v);
    else if (v && G_VALUE_HOLDS_INT64 (v)) total = (guint) g_value_get_int64 (v);
  }
  if (m) g_object_unref (m);
  if (err) g_error_free (err);
  return total;
}

static void on_notes_tab_selected (GObject *tv, GParamSpec *pspec, gpointer user_data) {
  BibleHistory *self = BIBLE_HISTORY (user_data);
  AdwTabPage *sel = adw_tab_view_get_selected_page (ADW_TAB_VIEW (tv));
  if (!sel) return;
  guint page_idx = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (sel), "notes-page-idx"));
  GtkWidget *child = adw_tab_page_get_child (sel);
  GtkWidget *fb = g_object_get_data (G_OBJECT (child), "postit-flowbox");
  if (fb) {
    notes_postit_board = GTK_FLOW_BOX (fb);
    gtk_flow_box_remove_all (notes_postit_board);
    self->notes_current_page = page_idx;
    _fetch_and_append_results_notes (self);
  }
}

static void rebuild_notes_tabs (BibleHistory *self) {
  g_autofree gchar *loc = tools_locale_get_default ();
  guint total = count_total_notes_for_locale (loc);
  guint per_tab = 24;
  guint num_tabs = (total == 0) ? 1 : ((total + per_tab - 1) / per_tab);
  if (!notes_tab_view) return;
  g_signal_handlers_block_by_func (notes_tab_view, on_notes_tab_selected, self);
  while (adw_tab_view_get_n_pages (notes_tab_view) > 0) {
    adw_tab_view_close_page (notes_tab_view, adw_tab_view_get_nth_page (notes_tab_view, 0));
  }
  for (guint t = 0; t < num_tabs; t++) {
    GtkWidget *sc = gtk_scrolled_window_new ();
    GtkWidget *fb = gtk_flow_box_new ();
    g_autofree gchar *tab_title = g_strdup_printf ("Aba %u", t + 1);
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_add_css_class (sc, "postit-board");
    gtk_flow_box_set_selection_mode (GTK_FLOW_BOX (fb), GTK_SELECTION_NONE);
    gtk_flow_box_set_homogeneous (GTK_FLOW_BOX (fb), TRUE);
    gtk_flow_box_set_max_children_per_line (GTK_FLOW_BOX (fb), 8);
    gtk_flow_box_set_min_children_per_line (GTK_FLOW_BOX (fb), 3);
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (sc), fb);
    g_object_set_data (G_OBJECT (sc), "postit-flowbox", fb);
    AdwTabPage *tp = adw_tab_view_append (notes_tab_view, sc);
    adw_tab_page_set_title (tp, tab_title);
    g_object_set_data (G_OBJECT (tp), "notes-page-idx", GUINT_TO_POINTER (t));
  }
  g_signal_handlers_unblock_by_func (notes_tab_view, on_notes_tab_selected, self);
  AdwTabPage *first = adw_tab_view_get_nth_page (notes_tab_view, 0);
  if (first) {
    adw_tab_view_set_selected_page (notes_tab_view, first);
    on_notes_tab_selected (G_OBJECT (notes_tab_view), NULL, self);
  }
}


static GtkWidget *
_create_notes_placeholder (void)
{
  GtkWidget *status_empty = adw_status_page_new ();

  const gchar      *url  = "https://teofanesp12.gitlab.io/bible/plugins-datas/";
  g_autofree gchar *link = NULL;
  g_autofree gchar *description = NULL;

  adw_status_page_set_icon_name (ADW_STATUS_PAGE (status_empty), "document-edit-symbolic");
  adw_status_page_set_title (ADW_STATUS_PAGE (status_empty), _("No Notes Found"));

  link = g_markup_printf_escaped ("<a href=\"%s\">%s</a>", url, _("plugins and data"));
  description = g_strdup_printf (_("You can download %s from our community; simply import the files into our internal manager."),
                                                   link);
  adw_status_page_set_description (ADW_STATUS_PAGE (status_empty), description);

  return status_empty;
}

static GtkWidget *
_create_marks_placeholder (void)
{
  GtkWidget *status_empty;

  status_empty = adw_status_page_new ();
  adw_status_page_set_icon_name (ADW_STATUS_PAGE (status_empty), "bookmark-new-symbolic");
  adw_status_page_set_title (ADW_STATUS_PAGE (status_empty), _("No Highlights Found"));
  adw_status_page_set_description (ADW_STATUS_PAGE (status_empty),
                                   _("You haven't highlighted or bookmarked any verses yet. Select a verse while reading to save it here."));

  return status_empty;
}

static void
bible_history_finalize (GObject *object)
{
  BibleHistory *self = BIBLE_HISTORY (object);

  g_ptr_array_unref (self->verses);

  G_OBJECT_CLASS (bible_history_parent_class)->finalize (object);
}

static void
bible_history_class_init (BibleHistoryClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = bible_history_finalize;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-history.ui");
  gtk_widget_class_bind_template_child (widget_class, BibleHistory, nav_view);
  gtk_widget_class_bind_template_child (widget_class, BibleHistory, btn_marks);
  gtk_widget_class_bind_template_child (widget_class, BibleHistory, btn_notes);

}

static void
bible_history_init (BibleHistory *self)
{
  //GSettings *settings = g_settings_new (APPLICATION_ID);
  gtk_widget_init_template (GTK_WIDGET (self));

  self->notes_current_page = 1;

  self->verses = g_ptr_array_new_with_free_func ((GDestroyNotify) g_object_unref);

  g_signal_connect (self->btn_marks, "clicked", G_CALLBACK (on_btn_marks_clicked), self);
  g_signal_connect (self->btn_notes, "clicked", G_CALLBACK (on_btn_notes_clicked), self);
}


static void
on_btn_marks_clicked (GtkButton *btn, gpointer user_data)
{
  BibleHistory *self = BIBLE_HISTORY (user_data);

  g_return_if_fail (self!=NULL);

  if (adw_navigation_view_find_page (self->nav_view, "marks")==NULL){
    AdwNavigationPage *page;
    GtkWidget         *scrolled;

    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

    GtkWidget *header_bar = adw_header_bar_new ();
    adw_header_bar_set_show_end_title_buttons (ADW_HEADER_BAR (header_bar), FALSE);
    gtk_box_append (GTK_BOX (box), header_bar);


    scrolled = gtk_scrolled_window_new ();
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand (scrolled, TRUE);

    self->marks_adj = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (scrolled));
    g_signal_connect (self->marks_adj, "value-changed", G_CALLBACK (_on_scroll_changed_marks), self);

    self->marks_list_results = GTK_LIST_BOX (gtk_list_box_new ());
    gtk_list_box_set_placeholder (self->marks_list_results, _create_marks_placeholder ());

    g_object_add_weak_pointer (G_OBJECT (self->marks_list_results), (gpointer *) &self->marks_list_results);

    _fetch_and_append_results_marks (self);

    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), GTK_WIDGET(self->marks_list_results));

    gtk_box_append (GTK_BOX (box), scrolled);

    /* Add New Page in Navigation */
    page = adw_navigation_page_new (box, _("Highlights History") );
    adw_navigation_page_set_tag (page, "marks");
    adw_navigation_view_add (self->nav_view, page);
  }else{
    _clear_list_box (self);
    notes_postit_board = NULL;
    _fetch_and_append_results_marks (self);
    gtk_adjustment_set_value (self->marks_adj, 0.0);
  }

  adw_navigation_view_push_by_tag (self->nav_view, "marks");
}
static void
on_btn_notes_clicked (GtkButton *btn, gpointer user_data)
{
  BibleHistory *self = BIBLE_HISTORY (user_data);

  g_return_if_fail (self!=NULL);

  if (adw_navigation_view_find_page (self->nav_view, "notes")==NULL){
    AdwNavigationPage *page;
    GtkWidget         *scrolled;

    GtkWidget *toolbar_view = adw_toolbar_view_new ();

    GtkWidget *header_bar = adw_header_bar_new ();
    adw_header_bar_set_show_end_title_buttons (ADW_HEADER_BAR (header_bar), FALSE);

    adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar_view), header_bar);


    notes_tab_view = ADW_TAB_VIEW (adw_tab_view_new ());
    notes_tab_bar = ADW_TAB_BAR (adw_tab_bar_new ());
    adw_tab_bar_set_view (notes_tab_bar, notes_tab_view);
    adw_tab_bar_set_autohide (notes_tab_bar, FALSE);
    adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar_view), GTK_WIDGET (notes_tab_bar));
    g_signal_connect (notes_tab_view, "notify::selected-page", G_CALLBACK (on_notes_tab_selected), self);
    rebuild_notes_tabs (self);
    adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar_view), GTK_WIDGET (notes_tab_view));

    /* Add New Page in Navigation */
    page = adw_navigation_page_new (toolbar_view, _("Notes History") );
    adw_navigation_page_set_tag (page, "notes");
    adw_navigation_view_add (self->nav_view, page);
  }else{
    gtk_adjustment_set_value (self->notes_adj, 0.0);
    _clear_list_box (self);
    _fetch_and_append_results_notes (self);
  }

  adw_navigation_view_push_by_tag (self->nav_view, "notes");
}


static void
_fetch_and_append_results_marks (BibleHistory *self){
  GPtrArray *marks;

  GSettings *settings = g_settings_new (APPLICATION_ID);
  g_autofree gchar* personal = NULL;

  GOrmContext *context;

  GError *error = NULL;
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  g_autofree gchar* locale = NULL;

  g_return_if_fail (self!=NULL);

  context = tools_context_get_default ();
  self->marks_is_loading = TRUE;

  g_orm_query_set_limit (query, 50);
  g_orm_query_set_page (query, self->marks_current_page);
  g_orm_query_set_order_by (query, "id DESC");


  marks = g_orm_models_filter (BIBLE_TYPE_MARK, query, &error, context);

  if (error) {
    g_warning ("Erro ao executar busca no banco: %s", error->message);
    g_clear_error (&error);
    self->marks_is_loading = FALSE;
    return;
  }

  if (marks->len == 0) {
    self->marks_is_loading = FALSE;
    return;
  }

  locale = tools_locale_get_default ();

  personal = g_settings_get_string (settings, "author");
  for (guint i = 0; i < marks->len; i++)
  {
    g_autofree gchar *title_text = NULL;
    g_autofree gchar *subtitle_text = NULL;
    Mark *mark = BIBLE_MARK (g_ptr_array_index (marks, i));
    g_autoptr (Book) book = NULL;
    Verse *verse = bible_verse_new ();

    GtkWidget *row = adw_action_row_new ();
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);

    if ( g_strcmp0 ( bible_mark_get_author_uid (mark), personal) == 0 ) {
      title_text = g_strdup (_("Personal Text Highlighting"));
    }else{
      g_autoptr(AuthorNote) author = bible_author_note_new ();
      bible_author_note_set_uid (author, bible_mark_get_author_uid (mark));
      g_orm_models_read ( G_ORM_MODELS (author),  context);

      title_text = g_strdup_printf ("%s",
                                    bible_author_note_get_public_name (author) );
    }

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title_text);

    book = bible_book_new_with_search (bible_mark_get_bNumber (mark), locale, context, &error);
    if (error!=NULL) {
      g_warning ("Erro ao procurar o Livro: %s", error->message);
      g_clear_error (&error);
      //continue;
    }else
      subtitle_text =  g_strdup_printf ("%s %d:%d", bible_book_get_bName (book),
                                                    bible_mark_get_cNumber (mark),
                                                    bible_mark_get_vNumber (mark) );

    adw_action_row_set_subtitle (ADW_ACTION_ROW (row), subtitle_text);

    bible_verse_set_book (verse, book);
    bible_verse_set_bNumber (verse, bible_mark_get_bNumber (mark));
    bible_verse_set_cNumber (verse, bible_mark_get_cNumber (mark));
    bible_verse_set_vNumber (verse, bible_mark_get_vNumber (mark));

    g_ptr_array_add (self->verses, verse);

    g_signal_connect (row, "activated", G_CALLBACK (_callback_verse_open), verse);

    gtk_list_box_append (self->marks_list_results, row);
  }

  self->marks_is_loading = FALSE;
}

static void
_fetch_and_append_results_notes (BibleHistory *self)
{
  GPtrArray *notes;
  GSettings *settings = g_settings_new (APPLICATION_ID);

  GOrmContext *context;
  g_autofree gchar* locale = NULL;

  GError *error = NULL;
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GValue locale_value = G_VALUE_INIT;

  g_autofree gchar* personal = NULL;

  g_return_if_fail (self!=NULL);

  context = tools_context_get_default ();
  self->notes_is_loading = TRUE;

  g_value_init (&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, tools_locale_get_default ());
  query = g_orm_query_filter (query, "locale", "=", &locale_value, NULL);

  g_orm_query_set_limit (query, 24);
  g_orm_query_set_page (query, self->notes_current_page);
  g_orm_query_set_order_by (query, "changeDt DESC");

  notes = g_orm_models_filter (BIBLE_TYPE_NOTE, query, &error, context);

  g_value_unset (&locale_value);
  if (error) {
    g_warning ("Erro ao executar busca no banco: %s", error->message);
    g_clear_error (&error);
    self->notes_is_loading = FALSE;
    return;
  }

  if (notes->len == 0) {
    self->notes_is_loading = FALSE;
    return;
  }

  locale = tools_locale_get_default ();

  personal = g_settings_get_string (settings, "author");
  for (guint i = 0; i < notes->len; i++)
  {
    g_autofree gchar *title_text = NULL;
    Note *note = BIBLE_NOTE (g_ptr_array_index (notes, i));
    g_autoptr (Book) book = NULL;
    Verse *verse = bible_verse_new ();

    GtkWidget *row = adw_action_row_new ();
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);

    if ( g_strcmp0 ( bible_note_get_author_uid (note), personal) == 0 ) {
      title_text = g_strdup_printf (_("<b>Personal Note</b> - <small>%s</small>"), bible_note_get_changeDt (note) );
    }else{
      g_autoptr(AuthorNote) author = bible_author_note_new ();
      bible_author_note_set_uid (author, bible_note_get_author_uid (note));
      g_orm_models_read ( G_ORM_MODELS (author),  context);

      title_text = g_strdup_printf ("<b>%s</b> - <small>%s</small>",
                                    bible_author_note_get_public_name (author),
                                    bible_note_get_changeDt (note) );
    }

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title_text);

    book = bible_book_new_with_search (bible_note_get_bNumber (note), locale, context, &error);
    if (error!=NULL) {
      g_warning ("Erro ao procurar o Livro: %s", error->message);
      g_clear_error (&error);
      adw_action_row_set_subtitle (ADW_ACTION_ROW (row), bible_note_get_note (note));
      //continue;
    }else{
      g_autofree gchar *subtitle_text = NULL;
      subtitle_text = g_strdup_printf ("<b>%s</b> %s", bible_book_get_bName (book), bible_note_get_note (note));
      adw_action_row_set_subtitle (ADW_ACTION_ROW (row), subtitle_text);
    }

    bible_verse_set_book (verse, book);
    bible_verse_set_bNumber (verse, bible_note_get_bNumber (note));
    bible_verse_set_cNumber (verse, bible_note_get_cNumber (note));
    bible_verse_set_vNumber (verse, bible_note_get_vNumber (note));

    g_ptr_array_add (self->verses, verse);

    g_signal_connect (row, "activated", G_CALLBACK (_callback_notes_open), verse);

    if (!notes_postit_board) {
      GtkWidget *board_row = gtk_list_box_row_new ();
      gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (board_row), FALSE);
      gtk_list_box_row_set_selectable (GTK_LIST_BOX_ROW (board_row), FALSE);
      notes_postit_board = GTK_FLOW_BOX (gtk_flow_box_new ());
      gtk_flow_box_set_selection_mode (notes_postit_board, GTK_SELECTION_NONE);
      gtk_flow_box_set_homogeneous (notes_postit_board, TRUE);
      gtk_flow_box_set_max_children_per_line (notes_postit_board, 8);
      gtk_flow_box_set_min_children_per_line (notes_postit_board, 3);
      gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (board_row), GTK_WIDGET (notes_postit_board));
      gtk_list_box_append (self->notes_list_results, board_row);
    }
    gtk_flow_box_append (notes_postit_board, create_postit_card_widget (self, note, book, verse, i));
  }
  self->notes_is_loading = FALSE;
}

static void
_on_scroll_changed_marks (GtkAdjustment *adjustment, gpointer user_data){
  BibleHistory *self = BIBLE_HISTORY (user_data);

  double value;
  double page_size;
  double upper;

  if (self->marks_is_loading)
    return;

  value = gtk_adjustment_get_value (adjustment);
  page_size = gtk_adjustment_get_page_size (adjustment);
  upper = gtk_adjustment_get_upper (adjustment);

  // Dispara o carregamento quando o usuário rolar até 90% do final da lista
  if (value + page_size >= upper - (page_size * 0.1)) {
    self->marks_current_page++;
    _fetch_and_append_results_marks (self);
  }
}
static void
_on_scroll_changed_notes (GtkAdjustment *adjustment, gpointer user_data){
  BibleHistory *self = BIBLE_HISTORY (user_data);

  double value;
  double page_size;
  double upper;

  if (self->notes_is_loading)
    return;

  value = gtk_adjustment_get_value (adjustment);
  page_size = gtk_adjustment_get_page_size (adjustment);
  upper = gtk_adjustment_get_upper (adjustment);

  // Dispara o carregamento quando o usuário rolar até 90% do final da lista
  if (value + page_size >= upper - (page_size * 0.1)) {
    self->notes_current_page++;
    _fetch_and_append_results_notes (self);
  }
}

static void
_callback_verse_open (GtkWidget *widget, gpointer   data){
  BibleWindow *win;
  Verse *verse = BIBLE_VERSE (data);
  // GOrmContext *context = NULL;

  g_return_if_fail (verse!=NULL);

  win = BIBLE_WINDOW( gtk_widget_get_root (widget) );

  bible_window_open_verses (win, bible_verse_get_book    (verse, NULL, NULL),
                                 bible_verse_get_cNumber (verse),
                                 bible_verse_get_vNumber (verse) );
}

static void
_callback_notes_open (GtkWidget *widget, gpointer   data){
  BibleDialogNotes *dialog;
  GOrmContext *context;
  Verse *verse = BIBLE_VERSE (data);

  g_return_if_fail (verse!=NULL);

  context = tools_context_get_default();

  dialog = bible_dialog_notes_new ( bible_verse_get_book    (verse, NULL, NULL),
                                    bible_verse_get_cNumber (verse),
                                    bible_verse_get_vNumber (verse),
                                    context);
  adw_dialog_present (ADW_DIALOG (dialog), GTK_WIDGET ( gtk_widget_get_root ( widget ) ));
}

static void
_clear_list_box (BibleHistory *self){
  g_return_if_fail (self!=NULL);

  if (self->marks_list_results != NULL) {
    gtk_list_box_remove_all (self->marks_list_results);
    gtk_list_box_set_placeholder (self->marks_list_results, _create_marks_placeholder ());
    self->marks_current_page = 1;
  }

  if (self->notes_list_results != NULL) {
    gtk_list_box_remove_all (self->notes_list_results);
    gtk_list_box_set_placeholder (self->notes_list_results, _create_notes_placeholder ());
    self->notes_current_page = 1;
  }

  if (self->verses != NULL) {
    g_ptr_array_unref (self->verses);
  }

  self->verses = g_ptr_array_new_with_free_func ((GDestroyNotify) g_object_unref);
}
