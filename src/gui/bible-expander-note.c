/* bible-expander-note.c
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

#include "bible-expander-note.h"

#include "../models/bibleNote.h"
#include "../models/bibleAuthorNote.h"

#include "../tools/tools_context.h"
#include "../tools/tools_locale.h"

struct _BibleExpanderNote
{
  AdwExpanderRow parent_instance;

  GtkButton   *btn_edit_or_save;
  GtkTextView *textview_note;

  gboolean    t_save;
  Note        *note;
  AuthorNote  *author;

  GOrmContext *context;
};

G_DEFINE_TYPE (BibleExpanderNote, bible_expander_note, ADW_TYPE_EXPANDER_ROW)

enum
{
  PROP_NONE,
  PROP_MODELS_NOTE,
  PROP_MODELS_AUTHOR
};

static void update_text_note (BibleExpanderNote *expander);
static void bible_expander_note_populate_note (BibleExpanderNote *expander);
static void on_btn_edit_or_save_clicked (GtkButton *btn, gpointer user_data);


static void
bible_expander_note_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  BibleExpanderNote *expander = BIBLE_EXPANDER_NOTE (object);

  switch (prop_id)
    {
    case PROP_MODELS_NOTE:
      {
        bible_expander_note_set_note (expander, BIBLE_NOTE ( g_value_get_object (value) ));
      }
      break;
    case PROP_MODELS_AUTHOR:
      {
        bible_expander_note_set_author (expander, BIBLE_AUTHOR_NOTE ( g_value_get_object (value) ));
      }
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_expander_note_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  BibleExpanderNote *expander = BIBLE_EXPANDER_NOTE (object);

  switch (prop_id)
    {
    case PROP_MODELS_NOTE:
      g_value_set_object (value, BIBLE_NOTE ( expander->note ) );
      break;
    case PROP_MODELS_AUTHOR:
      g_value_set_object (value, BIBLE_AUTHOR_NOTE ( expander->author ) );
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_expander_note_finalize (GObject *object)
{
  BibleExpanderNote *self = BIBLE_EXPANDER_NOTE (object);

  if (self->note)
    g_object_unref (self->note);
  if (self->author)
    g_object_unref (self->author);

  G_OBJECT_CLASS (bible_expander_note_parent_class)->finalize (object);
}

static void
bible_expander_note_class_init (BibleExpanderNoteClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize     = bible_expander_note_finalize;
  object_class->set_property = bible_expander_note_set_property;
  object_class->get_property = bible_expander_note_get_property;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-expander-note.ui");
  gtk_widget_class_bind_template_child (widget_class, BibleExpanderNote, btn_edit_or_save);
  gtk_widget_class_bind_template_child (widget_class, BibleExpanderNote, textview_note);

  /**
   * Note:note:
   *
   * The Note.
   */
  g_object_class_install_property (object_class, PROP_MODELS_NOTE,
                                     g_param_spec_object ("note", NULL, NULL,
                                                           BIBLE_TYPE_NOTE,
                                                           G_PARAM_READWRITE));

  /**
   * AuthorNote:author:
   *
   * The Author Note.
   */
  g_object_class_install_property (object_class, PROP_MODELS_AUTHOR,
                                     g_param_spec_object ("author", NULL, NULL,
                                                           BIBLE_TYPE_AUTHOR_NOTE,
                                                           G_PARAM_READWRITE));
}

static void
bible_expander_note_init (BibleExpanderNote *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  gtk_widget_remove_css_class (GTK_WIDGET(self->textview_note), "view");

  self->note = NULL;
  self->author = NULL;

  g_signal_connect(self->btn_edit_or_save, "clicked", G_CALLBACK(on_btn_edit_or_save_clicked), self);
}

BibleExpanderNote*
bible_expander_note_new (void)
{
  return g_object_new (BIBLE_TYPE_EXPANDER_NOTE, NULL);
}

void
bible_expander_note_set_note (BibleExpanderNote *expander, Note *note)
{
  g_return_if_fail (expander!=NULL);

  if (expander->note)
    g_object_unref (expander->note);

  if (note){
    expander->note = g_object_ref (note);
    bible_expander_note_set_author_uid (expander, bible_note_get_author_uid (expander->note));
  }else
    expander->note = NULL;

  update_text_note (expander);
  g_object_notify (G_OBJECT (expander), "note");
}

void
bible_expander_note_set_note_with_data (BibleExpanderNote *expander, guint bNumber, guint cNumber, guint vNumber)
{
  g_return_if_fail (expander!=NULL);

  if (expander->note)
    g_object_unref (expander->note);

  expander->note = bible_note_new_with_data (bNumber, cNumber, vNumber);
  bible_note_set_locale (expander->note, tools_locale_get_default ());

  g_object_notify (G_OBJECT (expander), "note");
}

void
bible_expander_note_set_author (BibleExpanderNote *expander,
                                AuthorNote        *author)
{
  g_return_if_fail (expander!=NULL);

  if (expander->author)
    g_object_unref (expander->author);

  if (author)
    expander->author = g_object_ref(author);
  else
    expander->author = NULL;

  g_object_notify (G_OBJECT (expander), "author");
}

void
bible_expander_note_set_author_uid (BibleExpanderNote *expander, const gchar* author_uid)
{
  GOrmContext *context;

  g_return_if_fail (expander!=NULL);
  g_return_if_fail (expander->note!=NULL);

  context = tools_context_get_default ();

  if (!author_uid){
    adw_preferences_row_set_title ( ADW_PREFERENCES_ROW (expander) ,
                                    _("Author Unknown"));
    //TODO create Author Unknown
    return;
  }

  if ( g_strcmp0( bible_note_get_author_uid (expander->note), author_uid )==0 ){
    if (expander->author){
      return;
    }
  }else{
    bible_note_set_author_uid (expander->note, author_uid);
    if (expander->author)
      g_object_unref (expander->author);
  }

  bible_expander_note_set_author ( expander, bible_author_note_new () );
  bible_author_note_set_uid (expander->author, author_uid);
  g_orm_models_read ( G_ORM_MODELS (expander->author),  context);

  adw_preferences_row_set_title ( ADW_PREFERENCES_ROW (expander) ,
                                 bible_author_note_get_public_name (expander->author) );

}

static void
on_btn_edit_or_save_clicked (GtkButton *btn, gpointer user_data)
{
  BibleExpanderNote *self = BIBLE_EXPANDER_NOTE (user_data);

  if (!self->t_save){
    gtk_widget_set_sensitive (GTK_WIDGET (self->textview_note), TRUE);
    adw_expander_row_set_expanded (ADW_EXPANDER_ROW (self), TRUE);

    gtk_button_set_icon_name (btn, "document-save-symbolic");

    self->t_save = TRUE;
    return;
  }

  bible_expander_note_action_save (self);
}

static void
update_text_note (BibleExpanderNote *expander)
{
  GtkTextBuffer *buffer;
  GtkTextIter iter;

  g_return_if_fail (expander!=NULL);
  g_return_if_fail (expander->note!=NULL);

  //TODO remover todo o texto anterior...
  // gtk_widget_set_sensitive (GTK_WIDGET(dialog->textview_note), TRUE );
  buffer = gtk_text_view_get_buffer (expander->textview_note);

  gtk_text_buffer_get_iter_at_offset (buffer, &iter, 0);
  gtk_text_buffer_begin_irreversible_action (buffer);

  gtk_text_buffer_insert_markup (buffer, &iter, bible_note_get_note(expander->note), -1);

  gtk_text_buffer_end_irreversible_action (buffer);
  // adw_expander_row_set_expanded (ADW_EXPANDER_ROW (expander), TRUE);
}

static void
bible_expander_note_populate_note (BibleExpanderNote *expander)
{
  GtkTextBuffer *buffer;
  GtkTextIter start, end;
  g_autofree gchar *text_note = NULL;

  g_return_if_fail (expander!=NULL);

  if (!expander->note)
    expander->note = bible_note_new ();

  buffer = gtk_text_view_get_buffer (expander->textview_note);
  gtk_text_buffer_get_start_iter(buffer, &start);
  gtk_text_buffer_get_end_iter(buffer, &end);

  text_note = gtk_text_buffer_get_text(buffer, &start, &end, TRUE);

  bible_note_set_note (expander->note, text_note);
}

void
bible_expander_note_action_save (BibleExpanderNote *expander)
{
  GDateTime *now = g_date_time_new_now_local();
  GOrmContext *context;

  g_return_if_fail (expander!=NULL);

  context = tools_context_get_default ();

  bible_expander_note_populate_note (expander);

  // TODO update mark icone default...
  bible_note_set_mark (expander->note, 1);

  if (now == NULL) {
    bible_note_set_changeDt (expander->note, "1991-01-01");
  }else{
    g_autofree gchar *date_str = g_date_time_format(now, "%Y-%m-%d");
    bible_note_set_changeDt (expander->note, g_strdup(date_str));

    g_date_time_unref(now);
  }

  g_orm_models_save ( G_ORM_MODELS (expander->note), context);

  adw_expander_row_set_expanded (ADW_EXPANDER_ROW (expander), FALSE);
}
