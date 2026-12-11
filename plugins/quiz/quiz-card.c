/* quiz-card.c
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

#include "quiz-card.h"

#include "tools/tools_context.h"
#include "tools/tools_locale.h"

#include "gui/bible-window.h"

#include "models/quizPunctuation.h"

#include <libgorm.h>

struct _QuizCard
{
  AdwBin parent_instance;

  GtkWindow           *parent;
  AdwWrapBox          *wrap_box;
  GtkLabel            *text_card;
  GtkLabel            *title_card;
  GtkListBox          *list_options;
  GtkButton           *talents;
  AdwAvatar           *medal_icone;

  Question  *question;
  Medal     *medal;

  GtkCheckButton **primeiro_check;
};

G_DEFINE_DYNAMIC_TYPE (QuizCard, quiz_card, ADW_TYPE_BIN)

static void quiz_card_append_question (QuizCard* card);

enum
{
  PROP_NONE,
  PROP_MODELS_QUESTION
};

static void
quiz_card_set_property (GObject      *object,
                         guint         prop_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  QuizCard *card = QUIZ_CARD (object);

  switch (prop_id)
    {
    case PROP_MODELS_QUESTION:
      {
        quiz_card_set_question (card, QUIZ_QUESTION ( g_value_get_object (value) ));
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
quiz_card_get_property (GObject    *object,
                         guint       prop_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  QuizCard *card = QUIZ_CARD (object);

  switch (prop_id)
    {
    case PROP_MODELS_QUESTION:
      g_value_set_object (value, QUIZ_QUESTION ( card->question ) );
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
open_tips (QuizCard *self)
{
  GtkWidget *label;
  GtkWidget *box;
  GtkWidget *toolbar_view, *header_bar;
  AdwDialog *dialog;
  g_autoptr(Book) book = NULL;
  GError *error = NULL;

  g_autofree gchar* tips = NULL;

  dialog = adw_dialog_new ();

  g_return_if_fail (self!=NULL);

  adw_dialog_set_title (dialog, _("Tips") );

  adw_dialog_set_content_width (dialog, 300);
  adw_dialog_set_content_height (dialog, 150);

  tips = g_strdup (quiz_question_get_tip (self->question));

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  if (tips && (g_strcmp0 (tips, "")!=0 ) )
    label = gtk_label_new ( tips );
  else
    label = gtk_label_new ( _("no tips available") );
  gtk_widget_set_halign (label, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (label, GTK_ALIGN_CENTER);

  gtk_box_append (GTK_BOX(box), label);

  /* Book Load... */
  book = bible_book_new_with_search ( quiz_question_get_bNumber_ref (self->question),
                                     tools_locale_get_default (), tools_context_get_default (), &error );
  if (error==NULL && book){
    g_autofree gchar* lb_str = NULL;

    if (quiz_question_get_vNumber_ref (self->question))
      lb_str = g_strdup_printf ("%s %d:%d", bible_book_get_bName (book), quiz_question_get_cNumber_ref (self->question), quiz_question_get_vNumber_ref (self->question) );
    else
      lb_str = g_strdup_printf ("%s %d", bible_book_get_bName (book), quiz_question_get_cNumber_ref (self->question) );

    label = gtk_label_new ( lb_str );
    gtk_widget_add_css_class (label, "dimmed");
    gtk_box_append (GTK_BOX(box), label);
  }

  // Cria uma ToolbarView para colocar o HeaderBar e o conteúdo
  toolbar_view = adw_toolbar_view_new ();
  header_bar = adw_header_bar_new ();

  // Garante que o botão de fechar padrão apareça
  adw_header_bar_set_show_title (ADW_HEADER_BAR (header_bar), TRUE);

  // Monta a estrutura dentro do ToolbarView
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar_view), header_bar);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar_view), box);

  // Define o ToolbarView como conteúdo do diálogo e apresenta
  adw_dialog_set_child (dialog, toolbar_view);

  adw_dialog_present (ADW_DIALOG (dialog), GTK_WIDGET ( gtk_widget_get_root ( GTK_WIDGET(self) ) ));
}

static void
refresh (QuizCard *self)
{
  g_autoptr (Question) quiz = NULL;
  GError *error = NULL;

  g_return_if_fail (self!=NULL);

  quiz = bible_question_new_ramdom (tools_locale_get_default (), tools_context_get_default (), &error);

  if (error!=NULL){
    g_warning ("%s", error->message);
    return;
  }

  if (!quiz)
    return;

  quiz_card_set_question (self, quiz);
}

static void
open (QuizCard *self)
{
  BibleWindow *win;
  g_autoptr(Book) book = NULL;
  GError *error=NULL;

  g_return_if_fail (self!=NULL);
  g_return_if_fail (self->question!=NULL);
  g_return_if_fail (self->parent!=NULL);

  win = BIBLE_WINDOW( self->parent );

  book = bible_book_new_with_search ( quiz_question_get_bNumber_ref (self->question),
                                     tools_locale_get_default (), tools_context_get_default (), &error );
  if (error!=NULL){
    g_warning ("%s", error->message);
    return;
  }

  if (!book){
    return;
  }

  bible_window_open_verses (win, book,
                            quiz_question_get_cNumber_ref (self->question),
                            quiz_question_get_vNumber_ref (self->question));

  gtk_window_close (GTK_WINDOW( gtk_widget_get_root(GTK_WIDGET(self)) ));
}

static void
quiz_card_finalize (GObject *object)
{
  QuizCard *self = QUIZ_CARD (object);

  if (self->question)
    g_object_unref (self->question);

  if (self->medal)
    g_object_unref (self->medal);

  G_OBJECT_CLASS (quiz_card_parent_class)->finalize (object);
}

static void
quiz_card_class_init (QuizCardClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = quiz_card_finalize;
  object_class->set_property = quiz_card_set_property;
  object_class->get_property = quiz_card_get_property;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "plugins/quiz/quiz-card.ui");
  gtk_widget_class_bind_template_child (widget_class, QuizCard, wrap_box);
  gtk_widget_class_bind_template_child (widget_class, QuizCard, text_card);
  gtk_widget_class_bind_template_child (widget_class, QuizCard, title_card);
  gtk_widget_class_bind_template_child (widget_class, QuizCard, list_options);
  gtk_widget_class_bind_template_child (widget_class, QuizCard, talents);
  gtk_widget_class_bind_template_child (widget_class, QuizCard, medal_icone);

  gtk_widget_class_install_action (widget_class, "quiz.card-open-tips", NULL, (GtkWidgetActionActivateFunc) open_tips);
  gtk_widget_class_install_action (widget_class, "quiz.card-refresh", NULL, (GtkWidgetActionActivateFunc) refresh);
  gtk_widget_class_install_action (widget_class, "quiz.card-open", NULL, (GtkWidgetActionActivateFunc) open);

  /**
   * Question:question
   *
   * The question quiz.
   */
  g_object_class_install_property (object_class, PROP_MODELS_QUESTION,
                                   g_param_spec_object ("question", NULL, NULL,
                                                        QUIZ_TYPE_QUESTION,
                                                        G_PARAM_READWRITE));
}

static void
quiz_card_class_finalize (QuizCardClass *klass)
{
}

static void
quiz_card_init (QuizCard *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  self->question = NULL;
  self->medal = NULL;
}

QuizCard*
quiz_card_new (Question *question, GtkWindow *parent)
{
  QuizCard *card = g_object_new (QUIZ_TYPE_CARD, NULL);

  card->parent = parent;

  quiz_card_set_question (card, question);

  return card;
}

void
quiz_card_set_question (QuizCard* card, Question *question)
{
  g_return_if_fail (card!=NULL);

  if (card->question){
    g_object_unref (card->question);

    gtk_widget_set_sensitive (GTK_WIDGET (card->list_options), TRUE);
  }

  if (question){
    g_autofree gchar* talents=NULL;
    g_autofree gchar* medal_code = g_strdup (quiz_question_get_medal_code (question));
    card->question = g_object_ref (question);

    gtk_label_set_markup (card->text_card, quiz_question_get_quiz(question) );
    quiz_card_append_question(card);

    talents = g_strdup_printf (_(" +%d talents "), quiz_question_get_talents(question) );
    gtk_button_set_label (card->talents, talents);

    if (medal_code!=NULL || g_strcmp0 (medal_code, "") != 0 ){
      g_autoptr (Medal) medal = NULL;
      GError *error = NULL;
      medal = quiz_medal_new_with_data(tools_locale_get_default (), medal_code,
                                       tools_context_get_default (), &error);
      if (error!=NULL){
        g_message ("Teste %s", error->message);
        g_clear_error (&error);
      }else{
        quiz_card_set_medal (card, medal);
      }
    }
  }else
    card->question = NULL;

  g_object_notify (G_OBJECT (card), "question");
}

void
quiz_card_set_medal (QuizCard* card, Medal *medal)
{
  g_return_if_fail (card!=NULL);

  if (card->medal){
    g_object_unref (card->medal);
  }

  if (medal){
    card->medal = g_object_ref(medal);
    if (quiz_medal_get_icone (medal)!=NULL || g_strcmp0 (quiz_medal_get_icone (medal), "")!=0 ){
      g_autofree gchar *path = g_build_filename (g_get_user_data_dir (),
                                                 "bible",
                                                 "static",
                                                 quiz_medal_get_icone (medal),
                                                 NULL);
      g_autoptr(GFile) file = g_file_new_for_path ( path );
      GError *error = NULL;

      g_autoptr(GdkTexture) texture = gdk_texture_new_from_file (file, &error);

      if (texture != NULL) {
        adw_avatar_set_custom_image (card->medal_icone, GDK_PAINTABLE (texture));
        gtk_widget_set_tooltip_text (GTK_WIDGET(card->medal_icone), quiz_medal_get_name (medal));

        gtk_widget_set_visible(GTK_WIDGET(card->medal_icone), TRUE);
      } else {
#ifdef DEBUG
        g_warning ("Não foi possível carregar o arquivo SVG em: %s", path);
        g_warning ("Error: %s", error!=NULL ? error->message : "");
#endif
        g_clear_error (&error);
        gtk_widget_set_visible(GTK_WIDGET(card->medal_icone), FALSE);
      }
    }else
      gtk_widget_set_visible(GTK_WIDGET(card->medal_icone), FALSE);
  }
  else{
    card->medal = NULL;
    gtk_widget_set_visible(GTK_WIDGET(card->medal_icone), FALSE);
  }
}

static void
on_option_toggled (GtkCheckButton *check_btn, GParamSpec *pspec, gpointer user_data)
{
  GtkWidget *linha = GTK_WIDGET (user_data);

  // Recuperamos o GObject Option que associamos à linha previamente
  Option *opcao  = g_object_get_data (G_OBJECT (linha), "option-data");
  QuizCard *card = QUIZ_CARD(g_object_get_data (G_OBJECT (linha), "card"));
  if (!opcao) return;

  // Verificamos se o rádio foi ATIVADO (marcado como a resposta atual)
  if (gtk_check_button_get_active (check_btn)) {
    GSettings *settings = g_settings_new (APPLICATION_ID);
    g_autofree gchar* author_uid = g_settings_get_string (settings, "author");
    g_autoptr(Punctuation) pct = NULL;

    pct = quiz_punctuation_new ();
    quiz_punctuation_set_user_code (pct, g_strdup(author_uid) );
    if (card->medal!=NULL)
      quiz_punctuation_set_medal_code (pct, quiz_medal_get_code (card->medal) );

    // Se a resposta estiver correta (correct == TRUE)
    if (quiz_option_get_correct (opcao)) {
      gtk_widget_add_css_class (linha, "success");
      gtk_widget_remove_css_class (linha, "error");
      quiz_punctuation_set_value (pct, quiz_question_get_talents (card->question) );
    } else {
      // Se a resposta estiver errada (correct == FALSE)
      gtk_widget_add_css_class (linha, "error");
      gtk_widget_remove_css_class (linha, "success");
      quiz_punctuation_set_value (pct, ((gint) quiz_question_get_talents (card->question)/-4 ) );
    }

    if (card->medal!=NULL)
      g_orm_models_save ( G_ORM_MODELS (pct), tools_context_get_default() );

    g_object_unref (settings);
  } else {
    // Se o rádio foi DESATIVADO (o usuário escolheu outra opção), limpamos as cores
    gtk_widget_remove_css_class (linha, "success");
    gtk_widget_remove_css_class (linha, "error");
  }

  gtk_widget_set_sensitive (GTK_WIDGET (gtk_widget_get_parent (linha)), FALSE);
}

static GtkWidget *
create_line_option (gpointer item, gpointer user_data)
{
  Option *model = QUIZ_OPTION (item);
  GtkWidget *check_btn = gtk_check_button_new ();
  QuizCard  *card = QUIZ_CARD(user_data);

  // Cria a linha padrão do Libadwaita
  GtkWidget *linha = adw_action_row_new ();

  // Vincula strings do GObject na interface (Unidirecional)
  g_object_bind_property (model, "text", linha, "title", G_BINDING_SYNC_CREATE);
  //g_object_bind_property (model, "subtitulo", linha, "subtitle", G_BINDING_SYNC_CREATE);

  if (*card->primeiro_check != NULL) {
    gtk_check_button_set_group (GTK_CHECK_BUTTON (check_btn), *card->primeiro_check);
  } else {
    *card->primeiro_check = GTK_CHECK_BUTTON (check_btn);
  }

  // Torna toda a AdwActionRow clicável para alternar o botão
  adw_action_row_set_activatable_widget (ADW_ACTION_ROW (linha), check_btn);
  adw_action_row_add_prefix (ADW_ACTION_ROW (linha), check_btn);

  // Sincroniza bidirecionalmente o estado do CheckButton com o GObject
  // g_object_bind_property (model, "selecionado",
  //                         check_btn, "active",
  //                         G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
  g_object_set_data (G_OBJECT (linha), "option-data", model);
  g_object_set_data (G_OBJECT (linha), "card", card);

  // Conecta o sinal para escutar quando este botão se torna ativo/inativo
  g_signal_connect (check_btn, "notify::active", G_CALLBACK (on_option_toggled), linha);

  return linha;
}

static void
quiz_card_append_question (QuizCard* card)
{
  GError *error=NULL;
  GListStore *modelo_lista;

  g_return_if_fail (card!=NULL);

  modelo_lista = quiz_question_get_options (card->question, tools_context_get_default(), &error);

  card->primeiro_check = g_new0 (GtkCheckButton *, 1);

  gtk_list_box_bind_model (GTK_LIST_BOX (card->list_options),
                           G_LIST_MODEL (modelo_lista),
                           create_line_option,
                           card, NULL);
}

void
quiz_card_register (GTypeModule *module)
{
  quiz_card_register_type (module);
}
