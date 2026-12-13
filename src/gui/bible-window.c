/* bible-window.c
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

#include "bible-window.h"
#include "bible-preferences.h"

#include "../tools/database.h"
#include "../tools/tools_locale.h"
#include "../models/bibleBook.h"
#include "../models/bibleRefs.h"
#include "../models/bibleVerse.h"
#include "../models/biblePromises.h"
#include "../models/quizQuestion.h"

#include "bible-card.h"
#include "bible-history.h"
#include "bible-search.h"
#include "bible-verses-carousel.h"
#include "bible-audio-book.h"

#include "../tools/bible-module-plugin.h"

#include <libpeas.h>

#include <gorm/database.h>
#include <gorm/query.h>
#include <gorm/models.h>
#include <gorm/context.h>

#include <gorm/tools/import_export.h>

#if HAVE_WEBKIT
#include <webkit/webkit.h>
#endif

#if HAVE_GSON
#include <glib.h>
#include <json-glib/json-glib.h>
#endif

static void
on_banner_button_clicked (AdwBanner *banner, gpointer user_data);

void
on_history_button_toggled (GtkToggleButton *button, gpointer user_data);

static void
on_stack_visible_child_changed (GObject *gobject, GParamSpec *pspec, gpointer user_data);


static void on_plugin_factory_setup (GtkListItemFactory *factory, GtkListItem *list_item, gpointer user_data);
static void on_plugin_factory_bind  (GtkListItemFactory *factory, GtkListItem *list_item, gpointer user_data);
static void on_plugin_activated     (GtkGridView *grid_view, guint position, gpointer user_data);

struct _BibleWindow
{
  AdwApplicationWindow  parent_instance;
  GOrmContext *context;

  /* Template widgets */
  GtkProgressBar      *database_progressbar;
  AdwNavigationView   *nav_view;
  AdwBanner           *banner;
  AdwViewStack        *view_stack;
  GtkBox              *box_home;
  GtkBox              *box_home_content;
  GtkBox              *box_reading_content;
  BibleCard           *promise;
  BibleSearch         *search_view;
  GtkLabel            *lbl_book_name;
  GtkButton           *btn_audiobook_play_pause;
  BibleAudioBook      *audiobook;
  GtkBox              *btn_kids;
  GtkBox              *btn_music;
  GtkBox              *btn_home;
  GtkToggleButton     *btn_history;

  GtkGridView         *list_modules;

#if HAVE_WEBKIT
  WebKitWebView       *webview_newsletter;
#endif
  gboolean ignore_change_view;
  gboolean reload_ui;
};

G_DEFINE_FINAL_TYPE (BibleWindow, bible_window, ADW_TYPE_APPLICATION_WINDOW)

#if HAVE_GSON
static gchar*
get_url_json (const gchar *locale, const gchar *propriedade) {
  g_autoptr(JsonParser) parser = json_parser_new();
  GError *error = NULL;

  JsonNode *root;
  JsonObject *root_object;

  const char *churches_json;

  churches_json = g_build_filename(APPLICATION_DATADIR, "data", "churches.json", NULL);

  // Carrega o arquivo JSON
  if (!json_parser_load_from_file (parser, churches_json, &error)) {
      g_warning("Erro ao carregar o JSON: %s", error->message);
      g_error_free(error);
      return NULL;
  }

  // Obtém o nó raiz do JSON (que é um objeto)
  root = json_parser_get_root(parser);
  root_object = json_node_get_object(root);

  // Verifica se o idioma (ex: "fr_FR") existe no JSON
  if (json_object_has_member(root_object, locale)) {
      JsonObject *locale_object = json_object_get_object_member(root_object, locale);

      // Verifica se a propriedade (ex: "home" ou "music") existe dentro do idioma
      if (json_object_has_member (locale_object, propriedade)) {
          const gchar *url = json_object_get_string_member(locale_object, propriedade);
          return g_strdup(url);
      }
  }

  return NULL;
}
#endif
#if HAVE_WEBKIT

static gchar*
get_default_home (void)
{
  g_autofree gchar *str=NULL;
  g_autofree gchar *locale=NULL;

  locale = tools_locale_get_default();

#if HAVE_GSON
  str = get_url_json (locale, "home");
#endif

  if (str == NULL) {
    g_autofree gchar* prefix = tools_locale_get_default_prefix();
    str = g_strdup ("https://www.youtube.com/@HernandesDiasLopesOficial");
  }

  // g_message ("URL Churches: %s", str);

  return g_strdup(str);
}

static void
on_home_clicked(GtkButton *btn, WebKitWebView *web_view) {
  g_autofree gchar *str=get_default_home();
  webkit_web_view_load_uri(web_view, str);
}

static void
on_kids_clicked(GtkButton *btn, WebKitWebView *web_view) {
  webkit_web_view_load_uri(web_view, "https://youtube.com/@Jardimdashist%C3%B3riasb%C3%ADblicas/playlists");
}

static void
on_music_clicked(GtkButton *btn, WebKitWebView *web_view) {
  webkit_web_view_load_uri(web_view, "https://youtube.com/watch?v=RmG55Rv8c18");
}
#endif

static void
audiobook_play_pause (GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
  BibleWindow *self;
  g_return_if_fail (user_data!=NULL);
  self = BIBLE_WINDOW (user_data);
  if (!self->audiobook)
    return;
  bible_audio_book_action_play_pause (self->audiobook);
  gtk_button_set_icon_name (self->btn_audiobook_play_pause,
                            gtk_button_get_icon_name (bible_audio_book_get_btn_play_pause (self->audiobook)));
}

static void
bible_window_class_finalize (GObject *object)
{
  //BibleWindow *self = BIBLE_WINDOW (object);

  //GdaConnection *conn = g_orm_context_get_conn (self->context);

  //gda_connection_close (conn, NULL);

  G_OBJECT_CLASS (bible_window_parent_class)->finalize (object);
}

static void
bible_window_class_init (BibleWindowClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  g_type_ensure(BIBLE_TYPE_CARD);
  g_type_ensure(BIBLE_TYPE_HISTORY);
  g_type_ensure(BIBLE_TYPE_SEARCH);
  g_type_ensure(BIBLE_TYPE_AUDIO_BOOK);
  // webkit_web_view_get_type();

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-window.ui");
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, database_progressbar);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, nav_view);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, banner);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, view_stack);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, box_home);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, box_home_content);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, box_reading_content);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, search_view);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, promise);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, lbl_book_name);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, btn_audiobook_play_pause);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, audiobook);
  // gtk_widget_class_bind_template_child (widget_class, BibleWindow, webview_newsletter);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, btn_kids);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, btn_music);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, btn_home);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, btn_history);
  gtk_widget_class_bind_template_child (widget_class, BibleWindow, list_modules);

  object_class->finalize = bible_window_class_finalize;

}

static void
bible_window_init (BibleWindow *self)
{
  GSimpleAction *action;
  AdwViewStackPage *page;
  GSettings *settings = g_settings_new ( APPLICATION_ID );

  gtk_widget_init_template (GTK_WIDGET (self));

  self->reload_ui = TRUE;

  self->context = bible_application_get_context (BIBLE_APPLICATION ( g_application_get_default () ));

  page = adw_view_stack_get_page (self->view_stack, adw_view_stack_get_child_by_name (self->view_stack, "newsletter") );
#if HAVE_WEBKIT
  {
    g_autofree gchar *wk_data = g_build_filename (g_get_user_data_dir (), "bible", "webkit-data", NULL);
    g_autofree gchar *wk_cache = g_build_filename (g_get_user_cache_dir (), "bible", "webkit-cache", NULL);
    g_autofree gchar *wk_cookies = g_build_filename (wk_data, "cookies.sqlite", NULL);
    g_mkdir_with_parents (wk_data, 0700);
    g_mkdir_with_parents (wk_cache, 0700);
    WebKitNetworkSession *wk_sess = webkit_network_session_new (wk_data, wk_cache);
    webkit_network_session_set_tls_errors_policy (wk_sess, WEBKIT_TLS_ERRORS_POLICY_IGNORE);
    WebKitCookieManager *wk_cm = webkit_network_session_get_cookie_manager (wk_sess);
    webkit_cookie_manager_set_persistent_storage (wk_cm, wk_cookies, WEBKIT_COOKIE_PERSISTENT_STORAGE_SQLITE);
    webkit_cookie_manager_set_accept_policy (wk_cm, WEBKIT_COOKIE_POLICY_ACCEPT_ALWAYS);
    self->webview_newsletter = WEBKIT_WEB_VIEW (g_object_new (WEBKIT_TYPE_WEB_VIEW, "network-session", wk_sess, NULL));
    g_object_unref (wk_sess);
  }

  gtk_widget_set_vexpand ( GTK_WIDGET (self->webview_newsletter), TRUE );
  gtk_widget_set_hexpand ( GTK_WIDGET (self->webview_newsletter), TRUE );

  webkit_web_view_load_uri(self->webview_newsletter, get_default_home());

  gtk_overlay_set_child ( GTK_OVERLAY (adw_view_stack_page_get_child (page)), GTK_WIDGET (self->webview_newsletter) );

  g_signal_connect(self->btn_home, "clicked", G_CALLBACK(on_home_clicked), self->webview_newsletter);
  g_signal_connect(self->btn_kids, "clicked", G_CALLBACK(on_kids_clicked), self->webview_newsletter);
  g_signal_connect(self->btn_music, "clicked", G_CALLBACK(on_music_clicked), self->webview_newsletter);
#else
  adw_view_stack_page_set_visible (page, FALSE);
#endif
  action = g_simple_action_new("audiobook_play_pause", NULL);
  g_signal_connect(action, "activate", G_CALLBACK(audiobook_play_pause), self);
  g_action_map_add_action(G_ACTION_MAP(self), G_ACTION(action));
  g_object_unref(action);

  g_signal_connect (self->banner, "button-clicked",
                  G_CALLBACK (on_banner_button_clicked), (gpointer)self);

  g_settings_bind (settings, "window-width",
                   self, "default-width",
                   G_SETTINGS_BIND_DEFAULT);

  g_settings_bind (settings, "window-height",
                   self, "default-height",
                   G_SETTINGS_BIND_DEFAULT);

  g_signal_connect(self->btn_history, "toggled", G_CALLBACK(on_history_button_toggled), self);
  g_signal_connect (self->view_stack, "notify::visible-child-name", G_CALLBACK (on_stack_visible_child_changed), self);
}

void
on_history_button_toggled (GtkToggleButton *button, gpointer user_data) {
  BibleWindow *self;
  g_return_if_fail (user_data!=NULL);

  self = BIBLE_WINDOW (user_data);

  if (self->ignore_change_view) return;

  self->ignore_change_view = TRUE;
  if (gtk_toggle_button_get_active (button)) {
    adw_view_stack_set_visible_child_name (self->view_stack, "history");
  } else {
    if (g_strcmp0 (adw_view_stack_get_visible_child_name (self->view_stack), "history") == 0) {
      adw_view_stack_set_visible_child_name (self->view_stack, "home");
    }
  }
  self->ignore_change_view = FALSE;
}

static void
on_stack_visible_child_changed (GObject *gobject, GParamSpec *pspec, gpointer user_data) {
  BibleWindow *self;
  AdwViewStack *stack = ADW_VIEW_STACK (gobject);
  const char *pagina_atual;

  g_return_if_fail (user_data!=NULL);

  self = BIBLE_WINDOW (user_data);

  if (self->ignore_change_view) return;

  pagina_atual = adw_view_stack_get_visible_child_name (stack);

  self->ignore_change_view = TRUE;

  if (g_strcmp0 (pagina_atual, "history") == 0) {
      gtk_toggle_button_set_active (self->btn_history, TRUE);
  } else {
      gtk_toggle_button_set_active (self->btn_history, FALSE);
  }
  self->ignore_change_view = FALSE;
}

void
bible_window_update_database (BibleWindow *self){
//  if (!tools_database_caminho_db_final_test()){
    tools_database_progress(self, GTK_WIDGET(self->database_progressbar), GTK_WIDGET (self->box_home_content));
//  }
}

void
bible_window_connection_open (BibleWindow *self){
  GError *error = NULL;

  gchar *caminho_db_final = tools_database_get_caminho_db_final();

  if (!g_file_test(caminho_db_final, G_FILE_TEST_EXISTS)) {
    adw_banner_set_title (ADW_BANNER (self->banner), _("Database not FOUND…"));
    adw_banner_set_button_label (ADW_BANNER (self->banner), _("Download"));
    adw_banner_set_revealed (ADW_BANNER (self->banner), TRUE);
    g_free (caminho_db_final);
    return;
  }
#ifdef DEBUG
  g_print ("Caminho final: %s\n", caminho_db_final);
#endif
  g_free (caminho_db_final);

  if (!g_orm_context_get_conn (self->context))
    g_orm_context_add_conn (self->context, g_orm_database_connection_open (g_orm_context_get_database (self->context), &error));

  if (error){
    adw_banner_set_title (ADW_BANNER (self->banner), _("Database not LOADED…"));
    adw_banner_set_button_label (ADW_BANNER (self->banner), _("Update"));
    adw_banner_set_revealed (ADW_BANNER (self->banner), TRUE);
    g_print ("%s\n", g_orm_database_connection_get_string (g_orm_context_get_database (self->context)));
    g_warning ("ALERTA CONN: %s", error->message);
    return;
  }

  // TODO verify locale is instale in database
}

void
bible_window_populate_home (BibleWindow *self){
  g_autoptr (Promises) promises = NULL;
  // GtkWidget *widget_antigo;

  GError *error = NULL;
  g_autofree gchar *locale = NULL;

  self->reload_ui = FALSE;

  if (!tools_database_caminho_db_final_test()){
    self->reload_ui = TRUE;
    return;
  }

  locale = tools_locale_get_default();

  promises = bible_promises_new_ramdom (self->context, &error);

  if (error!=NULL){
    self->reload_ui = TRUE;
    return;
  }

  bible_card_set_promises (self->promise, promises, locale, self->context, &error);

  if (error!=NULL){
    adw_banner_set_title (ADW_BANNER (self->banner), _("Language not found; please select a version"));
    adw_banner_set_button_label (ADW_BANNER (self->banner), _("Select"));
    adw_banner_set_revealed (ADW_BANNER (self->banner), TRUE);

    self->reload_ui = TRUE;

    gtk_widget_set_visible (GTK_WIDGET(self->promise), FALSE);
    return;
  } else
    gtk_widget_set_visible (GTK_WIDGET(self->promise), TRUE);

  if (gtk_grid_view_get_model (self->list_modules) == NULL)
  {
    BibleApplication *app     = BIBLE_APPLICATION (g_application_get_default ());
    GListModel *plugins_model = bible_application_get_plugins_model (app);
    g_autoptr (GtkListItemFactory) factory = gtk_signal_list_item_factory_new ();
    g_autoptr (GtkNoSelection) selection   = gtk_no_selection_new (g_object_ref (plugins_model));

    g_signal_connect (factory, "setup", G_CALLBACK (on_plugin_factory_setup), NULL);
    g_signal_connect (factory, "bind", G_CALLBACK (on_plugin_factory_bind), NULL);

    gtk_grid_view_set_factory (self->list_modules, factory);
    gtk_grid_view_set_model (self->list_modules, GTK_SELECTION_MODEL (selection));
    g_signal_connect (self->list_modules, "activate", G_CALLBACK (on_plugin_activated), self);
  }

}

void
bible_window_populate_desktop (BibleWindow *self){
  GOrmQuery *query = g_orm_query_new ();
  GError *error = NULL;

  GValue locale_value = G_VALUE_INIT;

  GPtrArray *refs;

  if (!tools_database_caminho_db_final_test()){
    self->reload_ui = TRUE;
    return;
  }

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, tools_locale_get_default());
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);


  //query = g_orm_query_filter (query, "idade","=","##idade::int", G_ORM_OPERATOR_OR, NULL);//, G_ORM_OPERATOR_OR

  refs = g_orm_models_filter (BIBLE_TYPE_BOOK, query, &error, self->context);

  if (error){
    g_warning ("ALERTA FILTER BOOKs: %s", error->message);
    self->reload_ui = TRUE;
  }

  bible_search_update_factory (self->search_view);
  bible_search_set_model ( self->search_view, bible_book_get_objects (refs) );

  //g_value_unset(&meu_valor);
  g_value_unset(&locale_value);
}

static void
on_banner_button_clicked (AdwBanner *banner, gpointer user_data){
  g_autofree gchar *caminho_db_final = tools_database_get_caminho_db_final();
  BibleWindow *win = BIBLE_WINDOW(user_data);

  adw_banner_set_revealed (banner, FALSE);

  if (!g_file_test(caminho_db_final, G_FILE_TEST_EXISTS)) {
    bible_window_update_database (win);
    return;
  }

  if ( !gtk_widget_is_visible (GTK_WIDGET(win->promise)) ){
    AdwDialog *dialog = bible_preferences_dialog_new();

    win->reload_ui = TRUE;

    bible_preferences_dialog_focus_locale (BIBLE_PREFERENCES_DIALOG (dialog));
    g_signal_connect_swapped (ADW_DIALOG (dialog), "closed", G_CALLBACK (bible_window_reload), win);

    adw_dialog_present (ADW_DIALOG (dialog), GTK_WIDGET (win));

    bible_preferences_dialog_focus_locale (BIBLE_PREFERENCES_DIALOG (dialog));
    return;
  }

  bible_window_reload (win);
}

/* Callbacks da Factory para o GtkGridView usando a interface */
static void
on_plugin_factory_setup (GtkListItemFactory *factory, GtkListItem *list_item, gpointer user_data)
{
  GtkWidget *image;
  GtkWidget *label;
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 8);
  gtk_widget_set_margin_top (box, 12);
  gtk_widget_set_margin_bottom (box, 12);
  gtk_widget_set_margin_start (box, 8);
  gtk_widget_set_margin_end (box, 8);
  gtk_widget_set_valign (box, GTK_ALIGN_CENTER);
  gtk_widget_set_halign (box, GTK_ALIGN_CENTER);

  image = gtk_image_new ();
  gtk_image_set_pixel_size (GTK_IMAGE (image), 32);

  label = gtk_label_new (NULL);
  gtk_label_set_wrap (GTK_LABEL (label), TRUE);
  gtk_label_set_justify (GTK_LABEL (label), GTK_JUSTIFY_CENTER);
  gtk_label_set_max_width_chars (GTK_LABEL (label), 16);
  gtk_widget_add_css_class (label, "heading");

  gtk_box_append (GTK_BOX (box), image);
  gtk_box_append (GTK_BOX (box), label);
  gtk_list_item_set_child (list_item, box);
}

static void
on_plugin_factory_bind (GtkListItemFactory *factory, GtkListItem *list_item, gpointer user_data)
{
  BibleModulePlugin *plugin = BIBLE_MODULE_PLUGIN (gtk_list_item_get_item (list_item));
  GtkWidget *box = gtk_list_item_get_child (list_item);
  GtkWidget *image = gtk_widget_get_first_child (box);
  GtkWidget *label = gtk_widget_get_next_sibling (image);

  gtk_image_set_from_icon_name (GTK_IMAGE (image), bible_module_plugin_get_icon_name (plugin));
  gtk_label_set_text (GTK_LABEL (label), bible_module_plugin_get_title (plugin));
}

static void
on_plugin_activated (GtkGridView *grid_view, guint position, gpointer user_data)
{
  BibleWindow *self = BIBLE_WINDOW (user_data);
  GListModel *model = G_LIST_MODEL (gtk_grid_view_get_model (grid_view));
  g_autoptr (BibleModulePlugin) plugin = g_list_model_get_item (model, position);

  if (plugin != NULL)
    bible_module_plugin_open_window (plugin, GTK_WINDOW (self));
}

GOrmContext*
bible_window_get_context (BibleWindow *window)
{
  g_return_val_if_fail (window!=NULL, NULL);
  return window->context;
}

AdwNavigationView*
bible_window_get_nav_view (BibleWindow *window)
{
  g_return_val_if_fail (window!=NULL, NULL);
  return window->nav_view;
}

GtkBox*
bible_window_get_box_reading_content (BibleWindow *window)
{
  g_return_val_if_fail (window!=NULL, NULL);
  return window->box_reading_content;
}

AdwViewStack*
bible_window_get_view_stack (BibleWindow *window)
{
  g_return_val_if_fail (window!=NULL, NULL);
  return window->view_stack;
}

BibleAudioBook*
bible_window_get_audiobook (BibleWindow *window)
{
  g_return_val_if_fail (window!=NULL, NULL);
  return window->audiobook;
}

void
bible_window_reload (BibleWindow *self)
{

  g_return_if_fail (self!=NULL);

  if (!self->reload_ui)
    return;

  self->reload_ui = FALSE;
  bible_window_connection_open ( BIBLE_WINDOW (self) );
  bible_window_populate_home (self);
  bible_window_populate_desktop (self);
}

void
bible_window_open_verses (BibleWindow *window, Book *book, guint chapter, guint verse)
{
  //gchar *tags;
  GtkWidget *widget_antigo;
  BibleVersesCarousel *cel;
  BibleAudioBook *audiobook;

  //tags = g_strdup_printf ("book-%d-chapter-%d",bible_refs_get_bNumber (refs), bible_refs_get_cNumber (refs));

//#ifdef DEBUG
//  g_print ("TAG: %s\n", tags);
//#endif

  // 1. Pega a referência do primeiro filho
  widget_antigo = gtk_widget_get_first_child(GTK_WIDGET( bible_window_get_box_reading_content (window) ));

  // 2. Se houver um filho, remove da box (isso libera a memória)
  if (widget_antigo != NULL) {
      gtk_box_remove(GTK_BOX(bible_window_get_box_reading_content (window)), widget_antigo);
  }

  cel = bible_verses_carousel_new (book, chapter, verse, bible_window_get_context (window) );
  gtk_box_append(GTK_BOX(bible_window_get_box_reading_content (window)), GTK_WIDGET(bible_verses_carousel_get_widget (cel)));

  gtk_label_set_text (window->lbl_book_name, g_strdup_printf ("- %s -", bible_book_get_bName (book)) );
  audiobook = bible_window_get_audiobook (window);
  bible_audio_book_set_book (audiobook, book);

  adw_view_stack_set_visible_child (bible_window_get_view_stack(window),
                                    adw_view_stack_get_child_by_name (bible_window_get_view_stack(window), "reading"));

//  g_free (tags);
}

void
bible_window_open_search (BibleWindow *window,
                          const gchar *terms)
{

  g_return_if_fail (window!=NULL || window->search_view!=NULL);

  bible_search_set_terms (window->search_view, terms);

  adw_view_stack_set_visible_child (bible_window_get_view_stack(window),
                                    adw_view_stack_get_child_by_name (bible_window_get_view_stack(window), "search"));
}

void
bible_window_go_to_reference (BibleWindow *window,
                              const gchar *bsBook,
                              guint cNumber,
                              guint fromvNumber,
                              guint tovNumber,
                              const gchar *version_code)
{
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  g_autofree gchar* locale = NULL;

  GValue locale_value = G_VALUE_INIT;
  GValue bsBook_value = G_VALUE_INIT;

  GPtrArray *books;
  GError *error = NULL;

  g_return_if_fail (window!=NULL);

  locale = tools_locale_get_default ();

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, locale);
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);

  g_value_init(&bsBook_value, G_TYPE_STRING);
  g_value_set_string (&bsBook_value, bsBook);
  query = g_orm_query_filter (query, "bsName","=", &bsBook_value, NULL);

  books = g_orm_models_filter (BIBLE_TYPE_BOOK, query, &error, window->context);

  if (books->len<=0){
    g_autoptr (GOrmQuery) qr = g_orm_query_new ();

    qr = g_orm_query_filter (qr, "bsName","=", &bsBook_value, NULL);
    books = g_orm_models_filter (BIBLE_TYPE_BOOK, qr, &error, window->context);

    if (books->len<=0){
      g_value_unset(&locale_value);
      g_value_unset(&bsBook_value);
      g_warning ("ALERT FILTER BOOKs REFERENCE OPEN: %s", error ? error->message : "");
      return;
    }else{
      Book *book = g_ptr_array_index (books, 0);
      if ( g_strcmp0 (locale, bible_book_get_locale (book) )!=0 ){
        g_autoptr (GOrmQuery) qr2 = g_orm_query_new ();
        GPtrArray *books2;

        GValue bNumber_value = G_VALUE_INIT;
        g_value_init(&bNumber_value, G_TYPE_UINT);
        g_value_set_uint (&bNumber_value, bible_book_get_bNumber (book));
        qr2 = g_orm_query_filter (qr2, "bNumber","=", &bNumber_value, NULL);

        qr2 = g_orm_query_filter (qr2, "locale","=", &locale_value, NULL);

        books2 = g_orm_models_filter (BIBLE_TYPE_BOOK, qr2, &error, window->context);

        g_value_unset(&bNumber_value);

        if (books2->len<=0){
          g_ptr_array_unref (books2);
        } else {
          g_ptr_array_unref (books);
          books = books2;
        }
      }
    }
  }

  g_value_unset(&locale_value);
  g_value_unset(&bsBook_value);

  bible_window_open_verses (window, g_ptr_array_index (books, 0), cNumber, fromvNumber);

  // g_ptr_array_unref (books);
  // FIXME não posso destruir ate o Carousel não ser Widget ou criar e finalize
}
