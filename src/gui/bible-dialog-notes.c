/* bible-dialog-notes.c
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

#include <glib/gi18n.h>

#include "bible-dialog-notes.h"
#include "bible-tabpage-noteverse.h"
#include "bible-expander-note.h"

#include "../tools/tools_locale.h"
#include "../tools/tools_context.h"

#include "../models/bibleBook.h"
#include "../models/bibleVerse.h"
#include "../models/bibleVersion.h"
#include "../models/bibleNote.h"

struct _BibleDialogNotes
{
  AdwDialog parent_instance;

  AdwPreferencesGroup *group_notes;
  AdwTabView          *verse_tabview;
  AdwComboRow         *combo_versions;

  guint bNumber, cNumber, vNumber;

  GOrmContext *context;

  // Variável para guardar o ID da conexão do sinal
  gulong tab_detached_handler_id;
};

G_DEFINE_TYPE (BibleDialogNotes, bible_dialog_notes, ADW_TYPE_DIALOG)

static void on_page_detached (AdwTabView *tab_view, AdwTabPage *page, int position, gpointer user_data);
static void on_combo_row_selected (GObject *combo_row, GParamSpec *pspec, gpointer user_data);
static void select_combo_per_version (AdwComboRow *combo_row, Version *version_alvo);

static void
dialog_save (BibleDialogNotes *self)
{
  BibleExpanderNote *expander=NULL;
  GtkWidget *row;
  guint index = 0;

  g_return_if_fail (self!=NULL);

  while ((row = adw_preferences_group_get_row (ADW_PREFERENCES_GROUP (self->group_notes), index)) != NULL) {
    expander = BIBLE_EXPANDER_NOTE (row);
    if ( BIBLE_IS_EXPANDER_NOTE(expander) ){
      bible_expander_note_action_save (expander);
    }

    index++;
  }

  adw_dialog_force_close ( ADW_DIALOG (self) );
}

static void
dialog_close (BibleDialogNotes *self)
{
  adw_dialog_force_close ( ADW_DIALOG (self) );
}

static void
bible_dialog_notes_dispose (GObject *object)
{
  BibleDialogNotes *self = BIBLE_DIALOG_NOTES (object);

  // Se o sinal ainda estiver conectado ao TabView, desconecta IMEDIATAMENTE
  if (self->verse_tabview && self->tab_detached_handler_id > 0) {
    if (g_signal_handler_is_connected (self->verse_tabview, self->tab_detached_handler_id)) {
      g_signal_handler_disconnect (self->verse_tabview, self->tab_detached_handler_id);
    }
    self->tab_detached_handler_id = 0;
  }

  G_OBJECT_CLASS (bible_dialog_notes_parent_class)->dispose (object);
}

static void
bible_dialog_notes_class_init (BibleDialogNotesClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = bible_dialog_notes_dispose;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-dialog-notes.ui");
  gtk_widget_class_bind_template_child (widget_class, BibleDialogNotes, group_notes);
  gtk_widget_class_bind_template_child (widget_class, BibleDialogNotes, verse_tabview);
  gtk_widget_class_bind_template_child (widget_class, BibleDialogNotes, combo_versions);

  gtk_widget_class_install_action (widget_class, "dialog.save", NULL, (GtkWidgetActionActivateFunc) dialog_save);
  gtk_widget_class_install_action (widget_class, "dialog.close", NULL, (GtkWidgetActionActivateFunc) dialog_close);
}

static void
bible_dialog_notes_init (BibleDialogNotes *self)
{
  GListStore *store;
  g_autoptr (GOrmQuery) query = NULL;
  GError *error=NULL;
  GtkExpression *expression;

  gtk_widget_init_template (GTK_WIDGET (self));

  self->tab_detached_handler_id = g_signal_connect (self->verse_tabview,
                                                    "page-detached",
                                                    G_CALLBACK (on_page_detached),
                                                    self);

  query = g_orm_query_new ();
  store = g_orm_models_filter_get_store (BIBLE_TYPE_VERSION, query, tools_context_get_default (), &error);

  if (store){
    adw_combo_row_set_model(self->combo_versions, G_LIST_MODEL(store));
    g_object_unref(store);
  }

  expression = gtk_property_expression_new(BIBLE_TYPE_VERSION, NULL, "version");
  adw_combo_row_set_expression(self->combo_versions, expression);

  g_signal_connect(self->combo_versions, "notify::selected-item", G_CALLBACK(on_combo_row_selected), self);
}

BibleDialogNotes*
bible_dialog_notes_new (Book *book, guint chapter, guint verse, GOrmContext *context)
{
  BibleDialogNotes* self = g_object_new (BIBLE_TYPE_DIALOG_NOTES, NULL);

  bible_dialog_notes_set_context (self, context);
  bible_dialog_notes_set_verse_with_data (self, bible_book_get_bNumber (book), chapter, verse);

  bible_dialog_notes_populate_notes (self);
  return self;
}

void
bible_dialog_notes_set_context (BibleDialogNotes* dialog, GOrmContext *context)
{
  g_return_if_fail (dialog!=NULL);

  dialog->context = context;
}

void
bible_dialog_notes_set_verse_with_data (BibleDialogNotes* dialog, guint bNumber, guint cNumber, guint vNumber)
{
  g_return_if_fail (dialog!=NULL);
  g_return_if_fail (dialog->context!=NULL);

  dialog->bNumber=bNumber;
  dialog->cNumber=cNumber;
  dialog->vNumber=vNumber;

//  bible_dialog_notes_append_page_verse (dialog, tools_locale_get_version(tools_locale_get_default()) );
  select_combo_per_version (dialog->combo_versions, tools_locale_get_version_object (TRUE) );
}

void
bible_dialog_notes_append_page_verse (BibleDialogNotes* dialog, Version *version)
{
  BibleTabPageNoteVerse* tab;

  g_return_if_fail (dialog!=NULL);

  tab = bible_tabpage_noteverse_new_with_version (dialog->bNumber, dialog->cNumber, dialog->vNumber, version);
  adw_tab_view_set_selected_page ( dialog->verse_tabview, bible_tabpage_noteverse_get_tab_page (tab, dialog->verse_tabview) );
}

void
bible_dialog_notes_populate_notes (BibleDialogNotes* dialog)
{
  GSettings *settings = g_settings_new (APPLICATION_ID);
  GPtrArray* notes;
  gboolean define_create = FALSE;
  BibleExpanderNote *expander_local=NULL;

  g_autofree gchar* personal = NULL;

  g_return_if_fail (dialog!=NULL);
  g_return_if_fail (dialog->context!=NULL);

  personal = g_settings_get_string (settings, "author");

  notes = bible_note_search__in ( tools_locale_get_default (),
                                  dialog->bNumber, dialog->cNumber, dialog->vNumber,
                                  dialog->context );

  expander_local = bible_expander_note_new ();

  for (guint i = 0; i < notes->len; i++) {
    Note *note = BIBLE_NOTE (g_ptr_array_index (notes, i));
    if ( g_strcmp0 ( bible_note_get_author_uid (note), personal) == 0 ){
      bible_expander_note_set_note (expander_local, note);
      define_create=TRUE;
    }
  }
  if (!define_create)
    bible_expander_note_set_note_with_data (expander_local, dialog->bNumber, dialog->cNumber, dialog->vNumber );

  bible_expander_note_set_author_uid (expander_local, personal);

  adw_expander_row_set_expanded (ADW_EXPANDER_ROW (expander_local), TRUE);
  adw_preferences_row_set_title ( ADW_PREFERENCES_ROW (expander_local) , _("Personal Note") );

  adw_preferences_group_add (dialog->group_notes, GTK_WIDGET (expander_local) );


  for (guint i = 0; i < notes->len; i++) {
    Note *note = BIBLE_NOTE (g_ptr_array_index (notes, i));
    BibleExpanderNote *expander;

    if ( g_strcmp0 ( bible_note_get_author_uid (note), personal) == 0 ){
      continue;
    }

    expander = bible_expander_note_new ();
    bible_expander_note_set_note (expander, note);

    adw_preferences_group_add (dialog->group_notes, GTK_WIDGET (expander) );
  }
  g_ptr_array_unref (notes);
}

static void
on_page_detached (AdwTabView *tab_view, AdwTabPage *page, int position, gpointer user_data)
{
  BibleDialogNotes *self;
  int total_pages;

  if (!ADW_IS_DIALOG (user_data))
    return;

  self = BIBLE_DIALOG_NOTES (user_data);
  total_pages = adw_tab_view_get_n_pages (tab_view);

  if (total_pages == 0) {
    // Desconecta temporariamente para evitar loops recursivos durante o fechamento
    if (self->tab_detached_handler_id > 0) {
      g_signal_handler_disconnect (tab_view, self->tab_detached_handler_id);
      self->tab_detached_handler_id = 0;
    }
    adw_dialog_force_close (ADW_DIALOG (self));
  }
}

static void
select_combo_per_version (AdwComboRow *combo_row, Version *version_alvo) {
  GListModel *model = adw_combo_row_get_model(combo_row);
  guint n_items;

  if (model == NULL) return;

  n_items = g_list_model_get_n_items(model);

  for (guint i = 0; i < n_items; i++) {
    gpointer item = g_list_model_get_item(model, i);
    Version *version = BIBLE_VERSION(item);

    if (bible_version_get_id (version) == bible_version_get_id (version_alvo)) {
      adw_combo_row_set_selected(combo_row, i);

      g_object_unref(item);
      return;
    }

    g_object_unref(item);
  }
}


static void
on_combo_row_selected(GObject *combo_row, GParamSpec *pspec, gpointer user_data) {
  BibleDialogNotes *self;
  GObject *selected_item = adw_combo_row_get_selected_item (ADW_COMBO_ROW(combo_row));

  self = BIBLE_DIALOG_NOTES (user_data);
  if (selected_item != NULL) {
    Version *version = BIBLE_VERSION(selected_item);

    // g_print("Selecionado - ID: %d, Nome: %s\n", bible_version_get_id (version), bible_version_get_version (version) );
    bible_dialog_notes_append_page_verse (self, version);

    // gtk_widget_queue_resize (GTK_WIDGET(self->verse_tabview) );
  }
}
