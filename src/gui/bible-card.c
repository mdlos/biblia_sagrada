/* bible-card.c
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

#include "bible-card.h"
#include "bible-card-studio.h"

#include "../models/bibleAuthorNote.h"
#include "../models/bibleBook.h"
#include "../models/bibleRefs.h"
#include "../models/biblePromises.h"
#include "../models/bibleTag.h"

#include "../tools/tools_context.h"
#include "../tools/tools_locale.h"

#include "bible-dialog-tags.h"
#include "bible-dialog-notes.h"
#include "bible-application.h"
#include "bible-window.h"

#include <libgorm.h>

struct _BibleCard
{
  AdwBin parent_instance;

  AdwWrapBox          *wrap_box;
  GtkWidget           *add_btn;
  GtkLabel            *text_card;
  GtkLabel            *title_card;

  Book      *book;
  Refs      *refs;
  Promises  *promise;
};

static void bible_card_add_tag (BibleCard *self, Tag *tag);
static void update_editor_font(GSettings *settings, gchar *key, gpointer user_data);

// static void update_editor_format (GSettings *settings, gchar *key, gpointer user_data);


static void export_image_cb (BibleCard *self, const gchar *a, GVariant *p) { open_card_image_studio (gtk_label_get_text (self->text_card), gtk_label_get_text (self->title_card), GTK_WIDGET (self)); }

G_DEFINE_TYPE (BibleCard, bible_card, ADW_TYPE_BIN)

enum
{
  PROP_NONE,
  PROP_MODELS_BOOK
};

static void
bible_card_set_property (GObject      *object,
                         guint         prop_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  BibleCard *card = BIBLE_CARD (object);

  switch (prop_id)
    {
    case PROP_MODELS_BOOK:
      {
        bible_card_set_book (card, BIBLE_BOOK ( g_value_get_object (value) ));
        // audiobook->book = g_value_get_object (value);
        // g_object_notify_by_pspec (G_OBJECT (editor), pspec);
      }
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_card_get_property (GObject    *object,
                         guint       prop_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  BibleCard *card = BIBLE_CARD (object);

  switch (prop_id)
    {
    case PROP_MODELS_BOOK:
      g_value_set_object (value, BIBLE_BOOK ( card->book ) );
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
remove_tag_cb (GtkWidget *tag)
{
  BibleCard *self =
    BIBLE_CARD (gtk_widget_get_ancestor (tag, BIBLE_TYPE_CARD));

  gint tag_id, promise_id;

  tag_id = atoi(gtk_widget_get_name (tag));
  promise_id = bible_promises_get_id (self->promise);

  if (tag_id && promise_id){
    GError *error = NULL;
    gchar *update_meta_sql = g_strdup_printf ("DELETE FROM m2m_promises_tags WHERE promise_id=%d AND tag_id=%d;", promise_id, tag_id);
    gda_connection_execute_non_select_command (g_orm_context_get_conn (tools_context_get_default()), update_meta_sql, &error);
    g_free (update_meta_sql);

    if (error!=NULL){
      g_warning ("WARNING: %s", error->message);
      return;
    }

  adw_wrap_box_remove (self->wrap_box, tag);
  }
}

static void
on_dialog_closed_cb (AdwDialog *dialog, gpointer user_data)
{
  BibleCard *self = BIBLE_CARD (user_data);
  GError *error = NULL;

  bible_card_populate_tag (self, tools_context_get_default(), &error);
}

static void
add_tag (BibleCard *self)
{
  BibleDialogTags *dialog = bible_dialog_tags_new ();

  bible_dialog_tags_set_promise (dialog, self->promise);

  g_signal_connect (ADW_DIALOG (dialog), "closed", G_CALLBACK (on_dialog_closed_cb), self);

  adw_dialog_present (ADW_DIALOG (dialog), GTK_WIDGET ( gtk_widget_get_root ( GTK_WIDGET(self) ) ));
}

static void
open_notes (BibleCard *self)
{
  // g_autoptr ( AuthorNote ) author = NULL;
  // g_autofree gchar *locale = tools_locale_get_default();
  BibleDialogNotes *dialog;
  // g_autoptr ( Verses ) verse = NULL;

  GOrmContext *context;

  g_return_if_fail (self!=NULL);

  if (!self->promise)
    return;

  context = tools_context_get_default();

  dialog = bible_dialog_notes_new ( self->book,
                                   bible_promises_get_cNumber (self->promise),
                                   bible_promises_get_tovNumber (self->promise),
                                   context);
  adw_dialog_present (ADW_DIALOG (dialog), GTK_WIDGET ( gtk_widget_get_root ( GTK_WIDGET(self) ) ));
}
static void
refresh (BibleCard *self)
{
  GError *error=NULL;
  GOrmContext *context = bible_application_get_context (BIBLE_APPLICATION (g_application_get_default ()));

  g_autoptr(Promises) promises = bible_promises_new_ramdom (context, &error);

  if (error!=NULL){
    g_warning ("ERROR REFRESH: %s", error->message);
    g_error_free (error);
    return;
  }

  bible_card_set_promises (self, promises, NULL, context, &error);

  if (error!=NULL){
    g_warning ("ERROR REFRESH SET: %s", error->message);
    g_error_free (error);
    return;
  }
}
static void
open (BibleCard *self)
{
  BibleWindow *win = BIBLE_WINDOW( gtk_widget_get_root (GTK_WIDGET(self)) );
  g_return_if_fail (self!=NULL);
  g_return_if_fail (self->book!=NULL);
  g_return_if_fail (self->refs!=NULL);

  if (self->promise)
    bible_window_open_verses (win, self->book, bible_refs_get_cNumber (self->refs), bible_promises_get_tovNumber (self->promise) );
  else
    bible_window_open_verses (win, self->book, bible_refs_get_cNumber (self->refs), 0);
}

static void
bible_card_finalize (GObject *object)
{
  BibleCard *self = BIBLE_CARD (object);

  if (self->book)
    g_object_unref (self->book);
  if (self->promise)
    g_object_unref (self->promise);

  G_OBJECT_CLASS (bible_card_parent_class)->finalize (object);
}

static void
bible_card_class_init (BibleCardClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = bible_card_finalize;
  object_class->set_property = bible_card_set_property;
  object_class->get_property = bible_card_get_property;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-card.ui");
  gtk_widget_class_bind_template_child (widget_class, BibleCard, wrap_box);
  gtk_widget_class_bind_template_child (widget_class, BibleCard, add_btn);
  gtk_widget_class_bind_template_child (widget_class, BibleCard, text_card);
  gtk_widget_class_bind_template_child (widget_class, BibleCard, title_card);

  gtk_widget_class_install_action (widget_class, "bible.card-add-tag", NULL, (GtkWidgetActionActivateFunc) add_tag);
  gtk_widget_class_install_action (widget_class, "bible.card-export-image", NULL, (GtkWidgetActionActivateFunc) export_image_cb);
  gtk_widget_class_install_action (widget_class, "bible.card-open-notes", NULL, (GtkWidgetActionActivateFunc) open_notes);
  gtk_widget_class_install_action (widget_class, "bible.card-refresh", NULL, (GtkWidgetActionActivateFunc) refresh);
  gtk_widget_class_install_action (widget_class, "bible.card-open", NULL, (GtkWidgetActionActivateFunc) open);

  /**
   * Book:book:
   *
   * The book.
   */
  g_object_class_install_property (object_class, PROP_MODELS_BOOK,
                                   g_param_spec_object ("book", NULL, NULL,
                                                        BIBLE_TYPE_BOOK,
                                                        G_PARAM_READWRITE));
}

static void
bible_card_init (BibleCard *self)
{
  GSettings *settings = g_settings_new (APPLICATION_ID);
  gtk_widget_init_template (GTK_WIDGET (self));

  self->promise = NULL;

  g_signal_connect(settings, "changed::font-family", G_CALLBACK(update_editor_font), self->text_card);
  g_signal_connect(settings, "changed::font-size", G_CALLBACK(update_editor_font), self->text_card);
  //g_signal_connect(settings, "changed::justification", G_CALLBACK(update_editor_format), self->text_card);
  // g_signal_connect(settings, "changed::locale", G_CALLBACK(update_editor_format), self->text_card);
  // TODO adicionar a mudança de locale...
  update_editor_font (settings, NULL, self->text_card);
  //update_editor_format (settings, NULL, self->text_card);
}

void
bible_card_set_promises (BibleCard *self, Promises *promises, gchar *locale, GOrmContext *context, GError **error)
{
  g_autoptr (Book) book = NULL;

  gtk_label_set_markup (self->text_card,
                        bible_promises_get_vText (promises, context, error));

  if (error && *error!=NULL)
    return;

  if (self->book)
    g_object_unref (self->book);

  if (locale == NULL){
    g_autofree gchar *locale2 = tools_locale_get_default();
    book = bible_promises_get_book (promises, locale2, context, error);
  } else {
    book = bible_promises_get_book (promises, locale, context, error);
  }

  if (error && *error!=NULL)
    return;

  bible_card_set_book (self, book);

  if (book == NULL){
    g_set_error (error, G_FILE_ERROR, G_FILE_ERROR_FAILED,
                 "Book not Found!");
    return;
  }

  if (bible_promises_get_fromvNumber (promises)!=0)
    gtk_label_set_text (self->title_card, g_strdup_printf ("%s %d:%d-%d",
                                                                     bible_book_get_bName (self->book),
                                                                     bible_promises_get_cNumber (promises),
                                                                     bible_promises_get_tovNumber (promises),
                                                                     bible_promises_get_fromvNumber (promises) ));
  else
    gtk_label_set_text (self->title_card, g_strdup_printf ("%s %d:%d",
                                                                     bible_book_get_bName (self->book),
                                                                     bible_promises_get_cNumber (promises),
                                                                     bible_promises_get_tovNumber (promises) ));

  self->refs = bible_refs_new_with_data (bible_book_get_bNumber (self->book),
                                         bible_promises_get_cNumber (promises),
                                         context, error);
  if (self->promise)
    g_object_unref (self->promise);
  self->promise = g_object_ref (promises);
  // g_object_unref (book);

  bible_card_populate_tag (self, context, error);
}

void
bible_card_set_book (BibleCard *card, Book *book)
{
  g_return_if_fail (card!=NULL);
  if (book)
    card->book = g_object_ref(book);
  else
    card->book = book;
  g_object_notify (G_OBJECT (card), "book");
}

void
bible_card_populate_tag (BibleCard *card, GOrmContext *context, GError **error)
{
  GPtrArray* tags;
  GtkWidget *sibling;
  g_autofree gchar *locale = tools_locale_get_default();

  g_return_if_fail (card!=NULL);

  // adw_wrap_box_remove_all (card->wrap_box);
  sibling = gtk_widget_get_prev_sibling (GTK_WIDGET (card->add_btn));
  while (sibling != NULL) {
    GtkWidget *next_to_delete = gtk_widget_get_prev_sibling (sibling);
    adw_wrap_box_remove (ADW_WRAP_BOX (card->wrap_box), sibling);
    sibling = next_to_delete;
  }

  tags = bible_promises_get_tags (card->promise, locale, context, error);

  if (error && *error!=NULL)
    return;

  for (guint i=0;i < tags->len;i++){
    Tag *tag = BIBLE_TAG (g_ptr_array_index (tags, i));
    bible_card_add_tag (card, tag);
  }

  g_ptr_array_unref (tags);
}

static void
bible_card_add_tag (BibleCard *self, Tag *tag)
{
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  GtkWidget *label = gtk_label_new ( bible_tag_get_text (tag) );
  GtkWidget *close_btn = gtk_button_new_from_icon_name ("window-close-symbolic");
  GtkWidget *last_tag;

  g_autofree gchar* tag_name = NULL;

  g_return_if_fail (self!=NULL);
  g_return_if_fail (tag!=NULL);

  tag_name = g_strdup_printf ("%d", bible_tag_get_id(tag) );
  gtk_widget_set_name (box, tag_name);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);
  gtk_widget_set_hexpand (label, TRUE);
  gtk_widget_set_margin_start (label, 10);

  gtk_widget_add_css_class (close_btn, "flat");
  gtk_widget_add_css_class (close_btn, "circular");

  gtk_widget_set_hexpand (box, FALSE);
  gtk_widget_add_css_class (box, "tag");
  gtk_widget_add_css_class (box, "card");
  gtk_widget_add_css_class (box, "view");

  gtk_box_append (GTK_BOX (box), label);
  gtk_box_append (GTK_BOX (box), close_btn);

  g_signal_connect_swapped (close_btn, "clicked", G_CALLBACK (remove_tag_cb), box);

  last_tag = gtk_widget_get_prev_sibling (self->add_btn);

  adw_wrap_box_insert_child_after (self->wrap_box, box, last_tag);

  //self->current_word = (self->current_word + 1) % self->text_length;
}

static void update_editor_font(GSettings *settings, gchar *key, gpointer user_data) {
  gchar *font_family = g_settings_get_string(settings, "font-family");
  gint font_size = g_settings_get_int(settings, "font-size");
  GdkDisplay *display;

  gchar *css = g_strdup_printf(".card-text { font-family: '%s'; font-size: %dpt; }", font_family, font_size);

  GtkCssProvider *provider = gtk_css_provider_new();
  gtk_css_provider_load_from_string(provider, css);

  display = gdk_display_get_default();
  gtk_style_context_add_provider_for_display(
      display,
      GTK_STYLE_PROVIDER(provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
  );

  g_free(font_family);
  g_free(css);
  g_object_unref(provider);
}

/*
static void
update_editor_format (GSettings *settings, gchar *key, gpointer user_data) {
  gint justification = g_settings_get_int(settings, "justification");
  GtkLabel *label = GTK_LABEL (user_data);

  gtk_label_set_justify (label, justification);
}
*/

