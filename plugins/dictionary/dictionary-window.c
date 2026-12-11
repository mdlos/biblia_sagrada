/* dictionary-window.c
 *
 * Copyright 2026 Teofanes Paz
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

#include <glib/gi18n.h>
#include <gorm/query.h>
#include <gorm/models.h>

#include "dictionary-window.h"

#include "models/bibleDictionary.h"
#include "tools/tools_locale.h"
#include "tools/tools_context.h"

struct _BibleDictionaryWindow
{
  AdwWindow          parent_instance;

  guint id;

  GSettings         *settings;
  GtkCssProvider    *provider;
  GOrmContext       *context;

  GtkScrolledWindow *result_search;

  /* Template widgets */
  AdwNavigationView *nav_view;
  GtkSearchEntry    *search_entry;
  GtkListBox        *list_results;
  AdwStatusPage     *status_empty;
  GtkLabel          *lbl_word_title;
  GtkLabel          *lbl_word_definition;


  /* Controle de Paginação */
  guint64         current_page;
  gchar           *current_text;
  gboolean        is_loading;
};

G_DEFINE_DYNAMIC_TYPE (BibleDictionaryWindow, bible_dictionary_window, ADW_TYPE_WINDOW)

static void _fetch_and_append_results (BibleDictionaryWindow *self);
static void update_editor_font (GSettings *settings, gchar *key, gpointer user_data);

static void
on_row_activated_cb (GtkListBox *box, GtkListBoxRow *row, gpointer user_data)
{
  BibleDictionaryWindow *self = BIBLE_DICTIONARY_WINDOW (user_data);

  // const gchar *tag_pk_str = gtk_widget_get_name (GTK_WIDGET (row));

  gtk_label_set_text (self->lbl_word_title, adw_preferences_row_get_title ( ADW_PREFERENCES_ROW (row) ));
  gtk_label_set_markup (self->lbl_word_definition, adw_action_row_get_subtitle (ADW_ACTION_ROW (row)));

  adw_navigation_view_push_by_tag (self->nav_view, "details");
}

static void
on_search_changed (GtkSearchEntry *entry, gpointer user_data)
{
  BibleDictionaryWindow *self = BIBLE_DICTIONARY_WINDOW (user_data);
  const gchar *terms = gtk_editable_get_text (GTK_EDITABLE (entry));

  g_clear_pointer (&self->current_text, g_free);
  if (terms != NULL && g_utf8_strlen (terms, -1) > 0)
    self->current_text = g_strdup (terms);

  self->current_page = 1;
  self->is_loading = TRUE;

  gtk_list_box_remove_all (self->list_results);
  _fetch_and_append_results (self);
}

static void
_on_scroll_changed (GtkAdjustment *adjustment, gpointer user_data)
{
  BibleDictionaryWindow *self = BIBLE_DICTIONARY_WINDOW (user_data);

  double value;
  double page_size;
  double upper;

  // Se já estiver carregando ou não houver texto, ignora
  if (self->is_loading )// || self->current_text == NULL || strlen (self->current_text) == 0
    return;

  value     = gtk_adjustment_get_value (adjustment);
  page_size = gtk_adjustment_get_page_size (adjustment);
  upper     = gtk_adjustment_get_upper (adjustment);

  // Dispara o carregamento quando o usuário rolar até 90% do final da lista
  if (value + page_size >= upper - (page_size * 0.1)) {
    self->current_page++;
    _fetch_and_append_results (self);
  }
}

static void
bible_dictionary_window_dispose (GObject *object)
{
  BibleDictionaryWindow *self = BIBLE_DICTIONARY_WINDOW (object);

  g_clear_object (&self->context);

  gtk_widget_dispose_template (GTK_WIDGET (self), BIBLE_TYPE_DICTIONARY_WINDOW);

  G_OBJECT_CLASS (bible_dictionary_window_parent_class)->dispose (object);
}

static void
bible_dictionary_window_finalize (GObject *object)
{
  BibleDictionaryWindow *self = BIBLE_DICTIONARY_WINDOW (object);

  g_object_unref (self->settings);

  G_OBJECT_CLASS (bible_dictionary_window_parent_class)->finalize (object);
}

static void
bible_dictionary_window_class_init (BibleDictionaryWindowClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose  = bible_dictionary_window_dispose;
  object_class->finalize = bible_dictionary_window_finalize;

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/org/temple/Bible/plugins/dictionary/dictionary-window.ui");

  gtk_widget_class_bind_template_child (widget_class, BibleDictionaryWindow, nav_view);
  gtk_widget_class_bind_template_child (widget_class, BibleDictionaryWindow, search_entry);
  gtk_widget_class_bind_template_child (widget_class, BibleDictionaryWindow, result_search);
  gtk_widget_class_bind_template_child (widget_class, BibleDictionaryWindow, list_results);
  gtk_widget_class_bind_template_child (widget_class, BibleDictionaryWindow, status_empty);
  gtk_widget_class_bind_template_child (widget_class, BibleDictionaryWindow, lbl_word_title);
  gtk_widget_class_bind_template_child (widget_class, BibleDictionaryWindow, lbl_word_definition);

}

static void
bible_dictionary_window_class_finalize (BibleDictionaryWindowClass *klass)
{
}

static void
bible_dictionary_window_init (BibleDictionaryWindow *self)
{
  GtkAdjustment *v_adjust;

  /* Inicializa as variáveis do seu controle de paginação */
  self->current_page = 1;
  self->current_text = NULL;
  self->is_loading = FALSE;

  /* Inicializa o template XML na instância atual */
  gtk_widget_init_template (GTK_WIDGET (self));

  self->settings = g_settings_new (APPLICATION_ID);
  self->id = g_random_int_range(1, 100);
  gtk_widget_set_name (GTK_WIDGET(self->lbl_word_definition), g_strdup_printf ("label-%d", self->id) );

  if (self->status_empty){
    const gchar *url = "https://teofanesp12.gitlab.io/bible/plugins-datas/#dictionary";
    g_autofree gchar *link = g_markup_printf_escaped ("<a href=\"%s\">%s</a>", url, _("plugins and data"));
    g_autofree gchar *description = g_strdup_printf (_("You can download %s from our community; simply import the files into our internal manager."),
                                                     link);

    adw_status_page_set_description (ADW_STATUS_PAGE (self->status_empty), description);
  }

  v_adjust = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (self->result_search));
  g_signal_connect (v_adjust, "value-changed", G_CALLBACK (_on_scroll_changed), self);

  g_signal_connect (self->list_results, "row-activated",
                    G_CALLBACK (on_row_activated_cb),
                    self);

  g_signal_connect (self->search_entry, "search-changed", G_CALLBACK (on_search_changed), self);

  g_signal_connect_object (self->settings, "changed::font-family", G_CALLBACK(update_editor_font), self, 0);
  g_signal_connect_object (self->settings, "changed::font-size",   G_CALLBACK(update_editor_font), self, 0);

  update_editor_font (self->settings, NULL, self);
}

void
bible_dictionary_window_register (GTypeModule *module)
{
  bible_dictionary_window_register_type (module);
}

BibleDictionaryWindow *
bible_dictionary_window_new (GtkWindow   *parent,
                             GOrmContext *context)
{
  BibleDictionaryWindow *self;

  self = g_object_new (BIBLE_TYPE_DICTIONARY_WINDOW,
                       "application", g_application_get_default (),
                       "transient-for", parent,
                       NULL);

  if (context != NULL)
    self->context = g_object_ref (context);

  _fetch_and_append_results (self);

  return self;
}

void
bible_dictionary_window_set_terms (BibleDictionaryWindow *self, const gchar* terms)
{
  g_return_if_fail (self!=NULL);

  gtk_editable_set_text ( GTK_EDITABLE (self->search_entry), terms );
}

void
bible_dictionary_window_search_and_navigate (BibleDictionaryWindow *self, const gchar *terms)
{
  GtkListBoxRow *first_row;
  GtkListBoxRow *second_row;

  g_return_if_fail (BIBLE_IS_DICTIONARY_WINDOW (self));

  /* Define o texto (dispara on_search_changed -> _fetch_and_append_results) */
  /* Bloqueia o sinal com delay do GtkSearchEntry para evitar busca duplicada */
  g_signal_handlers_block_by_func (self->search_entry, on_search_changed, self);
  gtk_editable_set_text (GTK_EDITABLE (self->search_entry), terms ? terms : "");
  g_signal_handlers_unblock_by_func (self->search_entry, on_search_changed, self);

  /* Executa a busca de forma síncrona e imediata */
  on_search_changed (self->search_entry, self);

  first_row  = gtk_list_box_get_row_at_index (self->list_results, 0);
  second_row = gtk_list_box_get_row_at_index (self->list_results, 1);

  if (first_row != NULL && second_row == NULL)
  {
    /* Apenas 1 resultado: preenche os detalhes e vai para 'details' */
    gtk_label_set_text (self->lbl_word_title,
                        adw_preferences_row_get_title (ADW_PREFERENCES_ROW (first_row)));
    gtk_label_set_markup (self->lbl_word_definition,
                          adw_action_row_get_subtitle (ADW_ACTION_ROW (first_row)));

    if (g_strcmp0 (adw_navigation_view_get_visible_page_tag (self->nav_view), "details") != 0)
      adw_navigation_view_push_by_tag (self->nav_view, "details");
  } else {
    /* Vários resultados (ou nenhum): volta/mantém na página 'search' */
    adw_navigation_view_pop_to_tag (self->nav_view, "search");
  }
}

static void
_fetch_and_append_results (BibleDictionaryWindow *self)
{
  GOrmContext *context;

  GError *error = NULL;
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GValue locale_value = G_VALUE_INIT;
  GValue vText_value  = G_VALUE_INIT;
  GPtrArray *objects;

  // Carrega o limite definido nas configurações do aplicativo
  GSettings *settings = g_settings_new (APPLICATION_ID);
  gint limit = g_settings_get_int (settings, "search-limit");
  g_object_unref (settings);

  context = self->context ? self->context : tools_context_get_default ();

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
    query = g_orm_query_filter (query, "term", "LIKE", &vText_value, NULL);
    g_free (query_str);
    g_value_unset (&vText_value);
  }

  // Configura o limite e a PAGINAÇÃO da libgorm
  g_orm_query_set_limit (query, limit);
  g_orm_query_set_page (query, self->current_page);

  // Executa o filtro de modelos no contexto global
  objects = g_orm_models_filter (BIBLE_TYPE_DICTIONARY, query, &error, context);

  g_value_unset (&locale_value);

  if (error) {
    g_warning ("Erro ao executar busca no banco: %s", error->message);
    g_clear_error (&error);
    self->is_loading = FALSE;
    return;
  }

  // Se a página atual veio vazia na paginação, apenas para o carregamento
  if (objects->len == 0) {
    self->is_loading = FALSE;
    return;
  }

  for (guint i = 0; i < objects->len; i++) {
    Dictionary *dict = BIBLE_DICTIONARY (g_ptr_array_index (objects, i));
    g_autofree gchar* tag_pk = NULL;

    GtkWidget *row = adw_action_row_new ();
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);

    tag_pk = g_strdup_printf ("%d", bible_dictionary_get_id (dict));
    gtk_widget_set_name (row, tag_pk);

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), bible_dictionary_get_term (dict) );
    adw_action_row_set_subtitle (ADW_ACTION_ROW (row), bible_dictionary_get_definition (dict));

    gtk_list_box_append (self->list_results, row);
  }

  // Desbloqueia para permitir novas paginações no scroll
  self->is_loading = FALSE;
  g_ptr_array_unref (objects);
}

static void
_update_display_css_font (BibleDictionaryWindow *self, guint id, gchar *font_family, guint font_size) {
  gchar *css;

  if (font_size < 12) font_size = 12;
  if (font_size > 48) font_size = 48;

  css = g_strdup_printf("#label-%d { font-family: '%s'; font-size: %dpt; }",
                        id, font_family, font_size);
#ifdef DEBUG
  g_message ("CSS: %s", css);
#endif

  if (self->provider)
    gtk_css_provider_load_from_string(self->provider, css);
  else{
    GdkDisplay *display = gdk_display_get_default();
    self->provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string(self->provider, css);
    gtk_style_context_add_provider_for_display(
        display,
        GTK_STYLE_PROVIDER(self->provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );
  }

  g_free(css);
}

static void
update_editor_font (GSettings *settings, gchar *key, gpointer user_data) {
  BibleDictionaryWindow *self = BIBLE_DICTIONARY_WINDOW (user_data);

  g_autofree gchar *font_family = NULL;
  guint font_size;

  g_return_if_fail (self!=NULL);

  font_family = g_settings_get_string(settings, "font-family");
  font_size = g_settings_get_int(settings, "font-size");

  _update_display_css_font (self, self->id, font_family, font_size);

}
