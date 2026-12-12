/* bible-author-form.c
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

#include "bible-author-form.h"

#include <glib/gi18n.h>
#include <glib/gstdio.h>

#include "../../models/bibleAuthorNote.h"
#include "../../models/quizMedal.h"
#include "../../models/quizPunctuation.h"

#include "../tools/tools_context.h"
#include "../tools/tools_locale.h"

struct _BibleAuthorForm
{
  AdwBin parent_instance;

  AdwAvatar     *avatar;
  AdwEntryRow   *full_name;
  AdwEntryRow   *public_name;
  AdwEntryRow   *email;
  GtkCalendar   *date_birth;
  GtkMenuButton *date_birth_button;
  GtkLabel      *file_chooser_label;
  GtkBox        *medals_box;
  AdwPreferencesGroup *group_medals;

  AuthorNote   *author;
};

enum
{
  PROP_NONE,
  PROP_MODELS_AUTHOR
};

G_DEFINE_FINAL_TYPE (BibleAuthorForm, bible_author_form, ADW_TYPE_DIALOG)


static void bible_author_form_populate_medals (BibleAuthorForm* self);

static gchar*
avatar_get_filename (BibleAuthorForm *self)
{
  g_autofree gchar* uid = NULL;
  g_autofree gchar* avatar_filename = NULL;
  g_autofree gchar* dirname = NULL;


  if (self->author)
    uid = g_strdup(bible_author_note_get_uid (self->author));
  else
    uid = g_strdup ("local");

  avatar_filename = g_build_filename (g_get_user_data_dir(), "bible", "users", uid, "avatar.png", NULL);

  dirname = g_path_get_dirname (avatar_filename);
  g_mkdir_with_parents (dirname, 0755);

  return g_strdup(avatar_filename);
}

static void
avatar_save_texture (BibleAuthorForm *self, GdkTexture *texture)
{
  g_autofree gchar* avatar_filename = NULL;
  if (!texture)
    return;

  avatar_filename = avatar_get_filename (self);

  gdk_texture_save_to_png (texture, avatar_filename);
}

static void
avatar_open_dialog_cb (GtkFileDialog     *dialog,
                       GAsyncResult      *result,
                       BibleAuthorForm   *self)
{
  GFile *file = gtk_file_dialog_open_finish (dialog, result, NULL);

  if (file) {
    GFileInfo *info;
    GdkTexture *texture;
    GError *error = NULL;

    info = g_file_query_info (file,
                              G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME,
                              G_FILE_QUERY_INFO_NONE,
                              NULL,
                              NULL);

    if (info)
      gtk_label_set_label (self->file_chooser_label,
                           g_file_info_get_display_name (info));

    gtk_widget_action_set_enabled (GTK_WIDGET (self), "user.remove", TRUE);

    texture = gdk_texture_new_from_file (file, &error);
    if (error) {
      g_critical ("Failed to create texture from file: %s", error->message);
      g_clear_error (&error);
    }

    adw_avatar_set_custom_image (self->avatar, texture ? GDK_PAINTABLE (texture) : NULL);
    avatar_save_texture (self, texture);

    g_clear_object (&info);
    g_clear_object (&texture);
    g_object_unref (file);
  }
}

static void
avatar_open_cb (BibleAuthorForm *self)
{
  GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (self));
  GtkFileDialog *dialog = gtk_file_dialog_new ();

  gtk_file_dialog_set_title (dialog, _("Select an Avatar"));

  gtk_file_dialog_open (dialog,
                        GTK_WINDOW (root),
                        NULL,
                        (GAsyncReadyCallback) avatar_open_dialog_cb,
                        self);

  g_object_unref (dialog);
}

static void
avatar_remove_cb (BibleAuthorForm *self)
{
  g_autofree gchar *avatar_filename = NULL;
  gtk_label_set_label (self->file_chooser_label, _("(None)"));
  gtk_widget_action_set_enabled (GTK_WIDGET (self), "user.remove", FALSE);
  adw_avatar_set_custom_image (self->avatar, NULL);

  // Recupera o caminho do arquivo (com liberação automática de memória)
  avatar_filename = avatar_get_filename (self);

  if (avatar_filename) {
    // Verifica se o arquivo realmente existe antes de tentar deletar
    if (g_file_test (avatar_filename, G_FILE_TEST_EXISTS)) {
      // Tenta deletar o arquivo
      if (g_unlink (avatar_filename) == -1) {
        g_warning ("Não foi possível remover o arquivo de avatar: %s", avatar_filename);
      }
    }
  }
}

static void
user_save_cb (BibleAuthorForm *self)
{
  bible_author_form_save (self);

  adw_dialog_force_close ( ADW_DIALOG (self) );
}

static void
user_close_cb (BibleAuthorForm *self)
{
  // TODO verify change info
  adw_dialog_force_close ( ADW_DIALOG (self) );
}

static void
on_date_birth_selected (GtkCalendar *calendar, gpointer user_data)
{
  // O user_data passado será o nosso GtkMenuButton
  BibleAuthorForm *self = BIBLE_AUTHOR_FORM (user_data);

  // 1. Obtém a data selecionada como um objeto GDateTime (retorna uma nova referência)
  GDateTime *date = gtk_calendar_get_date (calendar);

  if (date != NULL) {
    // 2. Formata a data estritamente para "AAAA-MM-DD"
    gchar *formatted_date = g_date_time_format (date, "%Y-%m-%d");
    GtkPopover *popover;

    // 3. Atualiza o texto do botão
    gtk_menu_button_set_label (self->date_birth_button, formatted_date);

    // 4. Fecha o popover automaticamente
    popover = gtk_menu_button_get_popover (self->date_birth_button);
    if (popover != NULL) {
        gtk_popover_popdown (popover);
    }

    // Limpeza de memória obrigatória em C
    g_free (formatted_date);
    g_date_time_unref (date);
  }
}

static void
bible_author_form_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  BibleAuthorForm *self = BIBLE_AUTHOR_FORM (object);

  switch (prop_id)
    {
    case PROP_MODELS_AUTHOR:
      {
        bible_author_form_set_author (self, BIBLE_AUTHOR_NOTE ( g_value_get_object (value) ));
      }
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_author_form_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  BibleAuthorForm *self = BIBLE_AUTHOR_FORM (object);

  switch (prop_id)
    {
    case PROP_MODELS_AUTHOR:
      g_value_set_object (value, BIBLE_AUTHOR_NOTE ( self->author ) );
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_author_form_finalize (GObject *object)
{
  BibleAuthorForm *self = BIBLE_AUTHOR_FORM (object);

  if (self->author)
    g_object_unref (self->author);

  G_OBJECT_CLASS (bible_author_form_parent_class)->finalize (object);
}

static void
bible_author_form_class_init (BibleAuthorFormClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize     = bible_author_form_finalize;
  object_class->set_property = bible_author_form_set_property;
  object_class->get_property = bible_author_form_get_property;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-author-form.ui");
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, avatar);
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, full_name);
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, public_name);
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, email);
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, date_birth);
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, date_birth_button);
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, file_chooser_label);
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, group_medals);
  gtk_widget_class_bind_template_child (widget_class, BibleAuthorForm, medals_box);

  gtk_widget_class_install_action (widget_class, "user.open", NULL, (GtkWidgetActionActivateFunc) avatar_open_cb);
  gtk_widget_class_install_action (widget_class, "user.remove", NULL, (GtkWidgetActionActivateFunc) avatar_remove_cb);
  gtk_widget_class_install_action (widget_class, "user.save", NULL, (GtkWidgetActionActivateFunc) user_save_cb);
  gtk_widget_class_install_action (widget_class, "user.close", NULL, (GtkWidgetActionActivateFunc) user_close_cb);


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
bible_author_form_init (BibleAuthorForm *self)
{
  //GSettings *settings = g_settings_new (APPLICATION_ID);
  gtk_widget_init_template (GTK_WIDGET (self));

  self->author = NULL;

  g_signal_connect (self->date_birth, "day-selected",
                    G_CALLBACK (on_date_birth_selected),
                    self);
}


BibleAuthorForm*
bible_author_form_new (void)
{
  BibleAuthorForm* self = g_object_new (BIBLE_TYPE_AUTHOR_FORM, NULL);

  return self;
}

BibleAuthorForm*
bible_author_form_new_with_default (void)
{
  GSettings *settings = g_settings_new (APPLICATION_ID);
  BibleAuthorForm* self = g_object_new (BIBLE_TYPE_AUTHOR_FORM, NULL);

  g_autofree gchar* uid = g_settings_get_string (settings, "author");

  g_autoptr(AuthorNote) author = bible_author_note_new ();
  bible_author_note_set_uid (author, uid);

  bible_author_form_set_author (self, author);
  g_object_unref (settings);
  return self;
}

void
bible_author_form_read (BibleAuthorForm* self)
{
  GOrmContext *context;
  g_autofree gchar* avatar_filename = NULL;
  g_autofree gchar *db_date = NULL;

  g_return_if_fail (self!=NULL);

  context = tools_context_get_default ();

  if (!self->author){
    self->author = bible_author_note_new ();
    bible_author_note_set_uid (self->author, "local");
  }

  g_orm_models_read ( G_ORM_MODELS (self->author),  context);

  gtk_editable_set_text (GTK_EDITABLE(self->full_name), bible_author_note_get_full_name (self->author) );
  gtk_editable_set_text (GTK_EDITABLE(self->public_name), bible_author_note_get_public_name (self->author) );

  //if (bible_author_note_get_date_birth (self->author)!=NULL)
  //  gtk_editable_set_text (GTK_EDITABLE(self->date_birth), bible_author_note_get_date_birth (self->author) );

  db_date = g_strdup (bible_author_note_get_date_birth (self->author));

  if (db_date != NULL && g_strcmp0 (db_date, "") != 0) {
    gchar *iso_format;
    GTimeZone *tz = g_time_zone_new_utc ();
    GDateTime *datetime;
    // 1. Atualiza o texto do botão visível na interface
    gtk_menu_button_set_label (GTK_MENU_BUTTON (self->date_birth_button), db_date);

    // 2. Converte a string "YYYY-MM-DD" para um objeto GDateTime do GLib
    iso_format = g_strdup_printf ("%sT00:00:00Z", db_date);
    datetime = g_date_time_new_from_iso8601 (iso_format, tz);

    if (datetime != NULL) {
      // 3. ATUALIZADO: Define a data do calendário usando a API moderna do GTK4
      gtk_calendar_set_date (self->date_birth, datetime);
      g_date_time_unref (datetime);
    }

    // Limpeza de memória
    g_time_zone_unref (tz);
    g_free (iso_format);
  } else {
    GDateTime *today = g_date_time_new_now_local ();
    // Caso não tenha data de nascimento no banco de dados, define o padrão visual
    gtk_menu_button_set_label (GTK_MENU_BUTTON (self->date_birth_button), "YYYY-MM-DD");

    // Define o calendário interno para o dia de hoje
    gtk_calendar_set_date (self->date_birth, today);
    g_date_time_unref (today);
  }

  if (bible_author_note_get_email (self->author)!=NULL)
    gtk_editable_set_text (GTK_EDITABLE(self->email), bible_author_note_get_email (self->author) );

  avatar_filename = avatar_get_filename (self);
  if (g_file_test (avatar_filename, G_FILE_TEST_EXISTS)){
    GError *error = NULL;
    GdkTexture *texture = gdk_texture_new_from_filename (avatar_filename, &error);

    if (error) {
      g_critical ("Failed to create texture from file: %s", error->message);
      g_clear_error (&error);
    }

    adw_avatar_set_custom_image (self->avatar, texture ? GDK_PAINTABLE (texture) : NULL);
    gtk_widget_action_set_enabled (GTK_WIDGET (self), "avatar.remove", TRUE);

    gtk_label_set_label (self->file_chooser_label, "~/<local>/bible/users/avatar.png" );

    g_clear_object (&texture);
  }else
    gtk_widget_action_set_enabled (GTK_WIDGET (self), "avatar.remove", FALSE);

  bible_author_form_populate_medals (self);
}

void
bible_author_form_save (BibleAuthorForm* self)
{
  GOrmContext *context;

  g_return_if_fail (self!=NULL || self->author!=NULL);

  context = tools_context_get_default ();

  bible_author_note_set_full_name   (self->author, gtk_editable_get_text (GTK_EDITABLE(self->full_name) ));
  bible_author_note_set_public_name (self->author, gtk_editable_get_text (GTK_EDITABLE(self->public_name) ));

  if ( g_strcmp0(gtk_menu_button_get_label (GTK_MENU_BUTTON (self->date_birth_button)), "YYYY-MM-DD")!=0 )
    bible_author_note_set_date_birth(self->author, gtk_menu_button_get_label (GTK_MENU_BUTTON (self->date_birth_button)));
  //bible_author_note_set_date_birth  (self->author, gtk_editable_get_text (GTK_EDITABLE(self->date_birth) ));
  bible_author_note_set_email       (self->author, gtk_editable_get_text (GTK_EDITABLE(self->email) ));

  g_orm_models_save ( G_ORM_MODELS (self->author),  context);
}

void
bible_author_form_set_author (BibleAuthorForm* self, AuthorNote *author)
{
  g_return_if_fail (self!=NULL);

  if (self->author)
    g_object_unref (self->author);

  if (author!=NULL)
    self->author = g_object_ref(author);
  else
    self->author = NULL;

  bible_author_form_read (self);

  g_object_notify (G_OBJECT (self), "author");
}

// 1. Definição do XML do template com marcadores de ID para os widgets que mudam
const gchar *ui_template =
  "<interface>"
  "  <object class='GtkBox' id='medal_item_box'>"
  "    <property name='orientation'>vertical</property>"
  "    <property name='spacing'>6</property>"
  "    <property name='width-request'>90</property>"
  "    <child>"
  "      <object class='AdwAvatar' id='avatar_medal'>"
  "        <property name='size'>64</property>"
  "        <property name='show-initials'>True</property>"
  "        <property name='halign'>center</property>"
  "      </object>"
  "    </child>"
  "    <child>"
  "      <object class='GtkLabel' id='label_name'>"
  "        <property name='justify'>center</property>"
  "        <property name='wrap'>True</property>"
  "        <property name='max-width-chars'>12</property>"
  "        <style>"
  "          <class name='title-4'/>"
  "        </style>"
  "      </object>"
  "    </child>"
  "    <child>"
  "      <object class='GtkLabel' id='label_pts'>"
  "        <style>"
  "          <class name='caption'/>"
  "          <class name='dim-label'/>"
  "        </style>"
  "      </object>"
  "    </child>"
  "  </object>"
  "</interface>";

static void
bible_author_form_populate_medals (BibleAuthorForm* self)
{
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GPtrArray *medals  = NULL;
  GError *error = NULL;
  GOrmContext *context;
  GtkWidget* child;

  GValue locale_value = G_VALUE_INIT;

  g_return_if_fail (self != NULL && self->author != NULL);

  context = tools_context_get_default ();

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string(&locale_value, tools_locale_get_default());
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);

  medals = g_orm_models_filter (QUIZ_TYPE_MEDAL, query, &error, context);

  g_value_unset(&locale_value);
  if (error != NULL || medals == NULL || medals->len < 1){
    if (error) g_clear_error (&error);
    gtk_widget_set_visible( GTK_WIDGET(self->group_medals), FALSE );
    return;
  }
  gtk_widget_set_visible( GTK_WIDGET(self->group_medals), TRUE );
  while ((child = gtk_widget_get_first_child(GTK_WIDGET(self->medals_box))) != NULL) {
    gtk_box_remove(GTK_BOX(self->medals_box), child);
  }

  for (guint i = 0; i < medals->len; i++){
    Medal *medal = QUIZ_MEDAL (g_ptr_array_index (medals, i));
    gint total = quiz_punctuation_get_total (bible_author_note_get_uid (self->author),
                                             quiz_medal_get_code (medal),
                                             context, &error);
    g_autoptr (GtkBuilder) builder = NULL;

    GtkWidget *medal_item_box;
    AdwAvatar *avatar_medal;
    GtkLabel  *label_name;
    GtkLabel  *label_pts;

    const gchar *name;
    g_autofree gchar *icone_path = NULL;
    g_autofree gchar *pts_text   = NULL;
    if (error != NULL) {
      g_clear_error (&error);
      continue; // Ignora se houver erro nesta medalha específica
    }

    builder = gtk_builder_new_from_string (ui_template, -1);

    medal_item_box = GTK_WIDGET (gtk_builder_get_object (builder, "medal_item_box"));
    avatar_medal   = ADW_AVATAR (gtk_builder_get_object (builder, "avatar_medal"));
    label_name     = GTK_LABEL (gtk_builder_get_object (builder, "label_name"));
    label_pts      = GTK_LABEL (gtk_builder_get_object (builder, "label_pts"));

    // Popula os dados dinâmicos da medalha
    // Define o nome da medalha
    name = quiz_medal_get_name (medal);
    gtk_label_set_text (label_name, name);
    adw_avatar_set_text (avatar_medal, name); // Iniciais automáticas com base no nome

    // Define o ícone/imagem (supondo que retorne o caminho de um arquivo ou gresource)
    icone_path = g_build_filename (g_get_user_data_dir (),
                                                     "bible",
                                                     "static",
                                                     quiz_medal_get_icone (medal),
                                                     NULL);
    if (icone_path != NULL) {
      g_autoptr (GdkTexture) texture = gdk_texture_new_from_filename (icone_path, NULL);
      if (texture != NULL) {
        adw_avatar_set_custom_image (avatar_medal, GDK_PAINTABLE (texture));
      }
    }

    // Define a pontuação formatada
    if ( quiz_medal_get_talents (medal) >= total){
      pts_text = g_strdup_printf ("%d/%d pts", total, quiz_medal_get_talents (medal));
    }else
      pts_text = g_strdup_printf ("%d pts", total);
    gtk_label_set_text (label_pts, pts_text);

    gtk_box_append (GTK_BOX (self->medals_box), medal_item_box);
  }

  g_ptr_array_unref (medals);
}
