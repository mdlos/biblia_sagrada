/* bible-shell-search-provider.c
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

#define G_LOG_DOMAIN "BibleShellSearchProvider"

#include <libgorm.h>

#include "config.h"

#include "tools_locale.h"
#include "tools_context.h"

#include "../models/bibleVerse.h"
#include "../models/bibleBook.h"
#include "../gui/bible-application.h"
#include "database.h"

#include "bible-shell-search-provider.h"
#include "bible-shell-search-provider-generated.h"

typedef struct
{
  GDBusMethodInvocation    *invocation;
  gchar                    **terms;
} PendingSearch;

struct _BibleShellSearchProvider
{
  GObject             parent;

  BibleShellSearchProvider2 *skel;

  PendingSearch      *pending_search;
  GHashTable         *events;
};


static gboolean
_get_initial_result_set_cb (BibleShellSearchProvider  *self,
                            GDBusMethodInvocation     *invocation,
                            gchar                     **terms,
                            BibleShellSearchProvider2 *skel);
static gboolean
_get_subsearch_result_set_cb (BibleShellSearchProvider  *self,
                              GDBusMethodInvocation     *invocation,
                              gchar                     **previous_results,
                              gchar                     **terms,
                              BibleShellSearchProvider2  *skel);
static gboolean
_get_result_metas_cb (BibleShellSearchProvider  *self,
                      GDBusMethodInvocation     *invocation,
                      gchar                     **results,
                      BibleShellSearchProvider2 *skel);
static gboolean
_activate_result_cb (BibleShellSearchProvider  *self,
                     GDBusMethodInvocation     *invocation,
                     gchar                     *result,
                     gchar                     **terms,
                     guint32                   timestamp,
                     BibleShellSearchProvider2 *skel);

static gboolean
_launch_search_cb (BibleShellSearchProvider  *self,
                   GDBusMethodInvocation     *invocation,
                   gchar                     **terms,
                   guint32                   timestamp,
                   BibleShellSearchProvider2 *skel);

G_DEFINE_FINAL_TYPE (BibleShellSearchProvider, bible_shell_search_provider, G_TYPE_OBJECT)

static void
bible_shell_search_provider_finalize (GObject *object)
{
  BibleShellSearchProvider *self = (BibleShellSearchProvider *) object;

  g_clear_pointer (&self->events, g_hash_table_destroy);
  g_clear_object (&self->skel);

  G_OBJECT_CLASS (bible_shell_search_provider_parent_class)->finalize (object);
}

static void
bible_shell_search_provider_class_init (BibleShellSearchProviderClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->finalize = bible_shell_search_provider_finalize;
}

static void
bible_shell_search_provider_init (BibleShellSearchProvider *self)
{
  self->events = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_object_unref);
  self->skel = bible_shell_search_provider2_skeleton_new ();

  g_signal_connect_object (self->skel,
                           "handle-get-initial-result-set",
                           G_CALLBACK (_get_initial_result_set_cb),
                           self, G_CONNECT_SWAPPED);
  g_signal_connect_object (self->skel,
                           "handle-get-subsearch-result-set",
                           G_CALLBACK (_get_subsearch_result_set_cb),
                           self, G_CONNECT_SWAPPED);
  g_signal_connect_object (self->skel,
                           "handle-get-result-metas",
                           G_CALLBACK (_get_result_metas_cb),
                           self, G_CONNECT_SWAPPED);
  g_signal_connect_object (self->skel,
                           "handle-activate-result",
                           G_CALLBACK (_activate_result_cb),
                           self, G_CONNECT_SWAPPED);
  g_signal_connect_object (self->skel,
                           "handle-launch-search",
                           G_CALLBACK (_launch_search_cb),
                           self, G_CONNECT_SWAPPED);
}


BibleShellSearchProvider*
bible_shell_search_provider_new (void)
{
  return g_object_new (BIBLE_TYPE_SHELL_SEARCH_PROVIDER,
                       NULL);
}

gboolean
bible_shell_search_provider_dbus_export (BibleShellSearchProvider  *self,
                                         GDBusConnection          *connection,
                                         const gchar              *object_path,
                                         GError                  **error)
{
  return g_dbus_interface_skeleton_export (G_DBUS_INTERFACE_SKELETON (self->skel), connection, object_path, error);
}

void
bible_shell_search_provider_dbus_unexport (BibleShellSearchProvider *self,
                                           GDBusConnection         *connection,
                                           const gchar             *object_path)
{
  if (g_dbus_interface_skeleton_has_connection (G_DBUS_INTERFACE_SKELETON (self->skel), connection))
    g_dbus_interface_skeleton_unexport_from_connection (G_DBUS_INTERFACE_SKELETON (self->skel), connection);
}
static void
_execute_search (BibleShellSearchProvider *self)
{
  GPtrArray *results = g_ptr_array_new_with_free_func (g_free);
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GError *error = NULL;

  guint version_id;

  gint limit = g_settings_get_int (g_settings_new (APPLICATION_ID), "search-limit");

  GValue locale_value = G_VALUE_INIT;
  GValue vText_value  = G_VALUE_INIT;

  GPtrArray *verses;

  gchar* query_str = g_strconcat ("%", g_strjoinv (" ", self->pending_search->terms), "%", NULL);

  g_application_hold (g_application_get_default ());

  version_id = tools_locale_get_version_default_or_ramdom ();

  if (version_id<=0){
    g_autofree gchar *locale = tools_locale_get_default();
    g_value_init(&locale_value, G_TYPE_STRING);
    g_value_set_string (&locale_value, locale);
    query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);
  } else {
    g_value_init(&locale_value, G_TYPE_INT);
    g_value_set_int (&locale_value, version_id);
    query = g_orm_query_filter (query, "version_id","=", &locale_value, NULL);
  }

  g_value_init(&vText_value, G_TYPE_STRING);
  g_value_set_string (&vText_value, query_str);
  query = g_orm_query_filter (query, "vText","LIKE", &vText_value, NULL);

  g_orm_query_set_limit (query, limit);
  //query = g_orm_query_filter (query, "idade","=","##idade::int", G_ORM_OPERATOR_OR, NULL);//, G_ORM_OPERATOR_OR

  verses = g_orm_models_filter (BIBLE_TYPE_VERSE, query, &error,
                                bible_application_get_context (BIBLE_APPLICATION (g_application_get_default ())) );

  g_value_unset(&locale_value);
  g_value_unset(&vText_value);
  g_free(query_str);

  for (guint i=0;i < verses->len;i++){
    Verse *verse = BIBLE_VERSE(g_ptr_array_index (verses, i));
    g_ptr_array_add (results, g_strdup_printf ("%d", bible_verse_get_id (verse) ));
  }

  // 3. Finaliza a string do array com NULL para o formato do D-Bus
  g_ptr_array_add (results, NULL);

  // 4. Retorna os resultados respondendo à invocação do D-Bus
  // Extranhamente dá error quando o results só tem NULL
  // O nome exato da função depende do prefixo usado no gdbus-codegen
  if (verses->len > 0)
    bible_shell_search_provider2_complete_get_initial_result_set (
        self->skel,
        self->pending_search->invocation,
        (const gchar * const *) results->pdata
    );

  g_ptr_array_unref (results);
  g_ptr_array_unref (verses);
}
static void
_schedule_search (BibleShellSearchProvider *self,
                  GDBusMethodInvocation    *invocation,
                  gchar                    **terms)
{
  BibleApplication *app = BIBLE_APPLICATION (g_application_get_default ());
  if (!tools_database_caminho_db_final_test() && !bible_application_get_update (app)){
    GError *error = NULL;
    bible_application_set_update(app, TRUE);
    tools_database_update(NULL, &error);
    bible_application_set_update(app, FALSE);
    if (error){
      g_warning ("Error ao Atualizar Banco de dados: %s", error->message);
      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(as)", NULL));
      return;
    }
  }

  /* don't attempt searches for a single character */
  if (g_strv_length (terms) == 1 && g_utf8_strlen (terms[0], -1) == 1){
    g_dbus_method_invocation_return_value (invocation, g_variant_new ("(as)", NULL));
    return;
  }
  if (self->pending_search != NULL){
    g_object_unref (self->pending_search->invocation);
    g_strfreev (self->pending_search->terms);

    g_application_release (g_application_get_default ());
  }
  else{
    self->pending_search = g_new0 (PendingSearch, 1);
  }

  self->pending_search->invocation = g_object_ref (invocation);
  self->pending_search->terms = g_strdupv (terms);

  _execute_search (self);
}
static gboolean
_get_initial_result_set_cb (BibleShellSearchProvider *self,
                           GDBusMethodInvocation     *invocation,
                           gchar                     **terms,
                           BibleShellSearchProvider2 *skel)
{
  _schedule_search (self, invocation, terms);
  return TRUE;
}

static gboolean
_get_subsearch_result_set_cb (BibleShellSearchProvider  *self,
                              GDBusMethodInvocation     *invocation,
                              gchar                     **previous_results,
                              gchar                     **terms,
                              BibleShellSearchProvider2 *skel)
{
  _schedule_search (self, invocation, terms);
  return TRUE;
}

static gboolean
_get_result_metas_cb (BibleShellSearchProvider  *self,
                      GDBusMethodInvocation     *invocation,
                      gchar                     **results,
                      BibleShellSearchProvider2 *skel)
{
  GVariantBuilder array_builder;
  g_variant_builder_init (&array_builder, G_VARIANT_TYPE ("aa{sv}"));

  for (gint i = 0; results[i] != NULL; i++) {
    g_autoptr(Verse) verse = bible_verse_new ();
    guint id = atoi(results[i]);
    gchar *title, *desc, *icon_name;
    g_autofree gchar *valid_desc = NULL;
    const gchar *raw_text;
    gchar *plain_text = NULL;
    GOrmContext *ctx = bible_application_get_context (BIBLE_APPLICATION (g_application_get_default ()));
    GError *error = NULL;

    g_autoptr(Book) book=NULL;

    // 1. Crie o dicionário para este resultado específico ('a{sv}')
    GVariantBuilder dict_builder;
    g_variant_builder_init (&dict_builder, G_VARIANT_TYPE ("a{sv}"));

    bible_verse_set_id (verse, id);

    g_orm_models_read (G_ORM_MODELS(verse),
                       ctx );

    book = bible_verse_get_book(verse, ctx, &error);
    if (book)
      title = g_strdup_printf ("%s %d:%d", bible_book_get_bName (book), bible_verse_get_cNumber (verse), bible_verse_get_vNumber (verse));
    else
      title = g_strdup_printf ("%s %d:%d", "Livro", bible_verse_get_cNumber (verse), bible_verse_get_vNumber (verse));
    raw_text = bible_verse_get_vText (verse);

    if (raw_text != NULL) {
        pango_parse_markup (raw_text, -1, 0, NULL, &plain_text, NULL, NULL);
    }

    if (plain_text == NULL) {
        plain_text = g_strdup (raw_text);
    }

    desc = g_strdup_printf ("%.100s...", plain_text);
    g_free (plain_text);

    valid_desc = g_utf8_make_valid (desc, -1);

    icon_name = g_strdup("system-search");

    // 2. Adicione os metadados obrigatórios no dicionário
    g_variant_builder_add (&dict_builder, "{sv}", "id", g_variant_new_string (results[i]));
    g_variant_builder_add (&dict_builder, "{sv}", "name", g_variant_new_string (title));
    g_variant_builder_add (&dict_builder, "{sv}", "gicon", g_variant_new_string (icon_name));
    g_variant_builder_add (&dict_builder, "{sv}", "description", g_variant_new_string (valid_desc));

    // 3. Adicione o dicionário finalizado ao array principal
    g_variant_builder_add_value (&array_builder, g_variant_builder_end (&dict_builder));

    g_free (title);
    g_free (desc);
    g_free (icon_name);
  }

  // 4. Envia a resposta de volta ao GNOME Shell através do D-Bus
  g_dbus_method_invocation_return_value (invocation, g_variant_new ("(aa{sv})", &array_builder));

//out:
  g_clear_object (&self->pending_search->invocation);
  g_clear_pointer (&self->pending_search->terms, g_strfreev);
  g_clear_pointer (&self->pending_search, g_free);
  g_application_release (g_application_get_default ());

  return TRUE;
}

static gboolean
_activate_result_cb (BibleShellSearchProvider  *self,
                     GDBusMethodInvocation     *invocation,
                     gchar                     *result,
                     gchar                     **terms,
                     guint32                   timestamp,
                     BibleShellSearchProvider2 *skel)
{
  gboolean success;
  GError *error = NULL;

  guint64 verse_id;

  GApplication *application;
  application = g_application_get_default ();

  success = g_ascii_string_to_unsigned (
      result,      // String original
      10,          // Base numérica (decimal)
      0,           // Valor mínimo aceito
      G_MAXUINT,   // Valor máximo aceito (limite do guint)
      &verse_id,   // Ponteiro para salvar o resultado
      &error       // Ponteiro para capturar erros
  );

  g_application_activate (application);

  if (success){
    g_autoptr (Verse) verse = NULL;
    GtkWindow *window;
    Book *book;// autoptr...

    verse = bible_verse_new ();
    bible_verse_set_id (verse, verse_id);

    g_orm_models_read ( G_ORM_MODELS(verse), tools_context_get_default() );
#ifdef DEBUG
    g_message ("SHELL SEARCH - Book: %d, Chapter: %d, Verse: %d", bible_verse_get_bNumber (verse), bible_verse_get_cNumber (verse), bible_verse_get_vNumber (verse) );
#endif
    book = bible_verse_get_book (verse, tools_context_get_default(), &error);

    if (error){
      g_warning ("%s", error->message);
      return FALSE;
    }

    window = gtk_application_get_active_window (GTK_APPLICATION (application));

    if (window!=NULL && BIBLE_IS_WINDOW(window)){
      bible_window_open_verses (BIBLE_WINDOW (window), book, bible_verse_get_cNumber (verse), bible_verse_get_vNumber (verse));
    }
  } else if (error){
    g_warning ("%s", error->message);
  }

  return TRUE;
}

static gboolean
_launch_search_cb (BibleShellSearchProvider  *self,
                   GDBusMethodInvocation     *invocation,
                   gchar                     **terms,
                   guint32                   timestamp,
                   BibleShellSearchProvider2 *skel)
{
  g_autofree gchar *terms_joined = NULL;
  GApplication *application;
  GtkWindow *window;

  application = g_application_get_default ();
  g_application_activate (application);
  terms_joined = g_strjoinv (" ", terms);

  window = gtk_application_get_active_window (GTK_APPLICATION (application));
  if (window!=NULL && BIBLE_IS_WINDOW(window)){
    bible_window_open_search (BIBLE_WINDOW (window), terms_joined);
  }
  return TRUE;
}
