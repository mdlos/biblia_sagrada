/* quiz-window.c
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

#include "quiz-window.h"
#include "quiz-card.h"
#include "models/quizQuestion.h"
#include "tools/tools_locale.h"

struct _BibleQuizWindow
{
  AdwWindow    parent_instance;

  GOrmContext *context;
  GtkWindow   *parent;

  /* Template widgets */
  GtkBox      *box_content;
};

G_DEFINE_DYNAMIC_TYPE (BibleQuizWindow, bible_quiz_window, ADW_TYPE_WINDOW)

static void
bible_quiz_window_load_question (BibleQuizWindow *self)
{
  g_autoptr (Question) quiz = NULL;
  GError *error = NULL;
  QuizCard *card;
  GtkWidget *child;

  if (!self->context)
    return;

  quiz = bible_question_new_ramdom (tools_locale_get_default (), self->context, &error);
  if (error != NULL)
    {
      g_warning ("[BibleQuizWindow] Erro ao carregar pergunta: %s", error->message);
      g_clear_error (&error);
      return;
    }

  if (!quiz)
  {
    GtkWidget *status_empty = adw_status_page_new ();
    /* Translators: Translate this URL to point to the localized documentation if available (e.g., .../bible/pt/plugins-datas/) */
    const gchar *url = "https://teofanesp12.gitlab.io/bible/plugins-datas/#quiz";
    g_autofree gchar *link = g_markup_printf_escaped ("<a href=\"%s\">%s</a>", url, _("plugins and data"));
    g_autofree gchar *description = g_strdup_printf (_("You can download %s from our community; simply import the files into our internal manager."),
                                                     link);
    adw_status_page_set_icon_name (ADW_STATUS_PAGE (status_empty), "dialog-question-symbolic");
    adw_status_page_set_title (ADW_STATUS_PAGE (status_empty), _("Test your knowledge"));
    adw_status_page_set_description (ADW_STATUS_PAGE (status_empty), description);

    gtk_box_append (self->box_content, GTK_WIDGET (status_empty));
    return;
  }

  child = gtk_widget_get_first_child (GTK_WIDGET (self->box_content));
  if (child != NULL)
    gtk_box_remove (self->box_content, child);

  card = quiz_card_new (quiz, self->parent);
  gtk_box_append (self->box_content, GTK_WIDGET (card));
}

static void
bible_quiz_window_dispose (GObject *object)
{
  BibleQuizWindow *self = BIBLE_QUIZ_WINDOW (object);

  g_clear_object (&self->context);
  gtk_widget_dispose_template (GTK_WIDGET (self), BIBLE_TYPE_QUIZ_WINDOW);

  G_OBJECT_CLASS (bible_quiz_window_parent_class)->dispose (object);
}

static void
bible_quiz_window_class_init (BibleQuizWindowClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = bible_quiz_window_dispose;

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/org/temple/Bible/plugins/quiz/quiz-window.ui");

  gtk_widget_class_bind_template_child (widget_class, BibleQuizWindow, box_content);
}

static void
bible_quiz_window_class_finalize (BibleQuizWindowClass *klass)
{
}

static void
bible_quiz_window_init (BibleQuizWindow *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}

void
bible_quiz_window_register (GTypeModule *module)
{
  bible_quiz_window_register_type (module);
}

BibleQuizWindow *
bible_quiz_window_new (GtkWindow   *parent,
                       GOrmContext *context)
{
  BibleQuizWindow *self;

  self = g_object_new (BIBLE_TYPE_QUIZ_WINDOW,
                       "application", g_application_get_default (),
                       "transient-for", parent,
                       NULL);

  if (context != NULL)
    self->context = g_object_ref (context);

  self->parent = parent;

  bible_quiz_window_load_question (self);

  return self;
}
