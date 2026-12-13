/* bible-tabpage-noteverse.c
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
#include <libgorm.h>

#include "bible-tabpage-noteverse.h"

#include "../models/bibleVerse.h"
#include "../models/bibleVersion.h"

#include "../tools/tools_context.h"

enum {
  PROP_0,
  PROP_VERSION,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

struct _BibleTabPageNoteVerse
{
  GtkBox parent_instance; // Alterado de GObject para GtkBox

  GtkTextView *verse_text;
  GtkButton   *btn_prev;
  GtkButton   *btn_next;

  AdwTabPage *tab_page;

  Version *version;

  guint book_number;
  guint chapter_number;
  guint min_verse;
  guint max_verse;
};

G_DEFINE_TYPE (BibleTabPageNoteVerse, bible_tabpage_noteverse, GTK_TYPE_BOX)

static void
bible_tabpage_noteverse_set_property (GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
  BibleTabPageNoteVerse *self = BIBLE_TABPAGE_NOTEVERSE (object);

  switch (prop_id) {
    case PROP_VERSION:
      bible_tabpage_noteverse_set_version (self, g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static void
bible_tabpage_noteverse_get_property (GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
  BibleTabPageNoteVerse *self = BIBLE_TABPAGE_NOTEVERSE (object);

  switch (prop_id) {
    case PROP_VERSION:
      g_value_set_object (value, self->version);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

// O método dispose limpa referências a outros GObjects para evitar vazamento de memória (Memory Leak)
static void
bible_tabpage_noteverse_dispose (GObject *object)
{
  BibleTabPageNoteVerse *self = BIBLE_TABPAGE_NOTEVERSE (object);

  // Libera a referência guardada de Version de forma segura
  g_clear_object (&self->version);

  G_OBJECT_CLASS (bible_tabpage_noteverse_parent_class)->dispose (object);
}

static gchar*
load_verse_text_from_db (BibleTabPageNoteVerse *self, guint verse_num)
{
  GError *error = NULL;
  g_autofree gchar *v_text = NULL;
  gchar *formatted;
  Verse *verse = bible_verse_new_with_data_version (bible_version_get_id (self->version), self->book_number, self->chapter_number, verse_num, tools_context_get_default (), &error);

  if (!verse) {
    if (error) g_error_free (error);
    return NULL;
  }

  v_text = g_strdup (bible_verse_get_vText(verse));
  // Opcional: Formata adicionando o número do versículo antes do texto
  formatted = g_strdup_printf ("[%d] %s", verse_num, v_text ? v_text : "");

  return formatted;
}

// Callback do Botão Anterior
static void
on_btn_prev_clicked (GtkButton *button, gpointer user_data)
{
  BibleTabPageNoteVerse *self = BIBLE_TABPAGE_NOTEVERSE (user_data);
  guint prev_verse;
  gchar *text;
  if (self->min_verse <= 1) return; // Evita menores que 1

  prev_verse = self->min_verse - 1;
  text = load_verse_text_from_db (self, prev_verse);

  if (text) {
    bible_tabpage_noteverse_set_text (self, text);
    self->min_verse = prev_verse;
    self->max_verse = prev_verse;
    gtk_widget_set_sensitive (GTK_WIDGET (self->btn_next), TRUE);
    gtk_widget_set_sensitive (GTK_WIDGET (self->btn_prev), prev_verse > 1);
    g_free (text);
  }
}

// Callback do Botão Próximo
static void
on_btn_next_clicked (GtkButton *button, gpointer user_data)
{
  BibleTabPageNoteVerse *self = BIBLE_TABPAGE_NOTEVERSE (user_data);
  guint next_verse = self->max_verse + 1;
  gchar *text = load_verse_text_from_db (self, next_verse);

  if (text) {
    bible_tabpage_noteverse_set_text (self, text);
    self->min_verse = next_verse;
    self->max_verse = next_verse;
    gtk_widget_set_sensitive (GTK_WIDGET (self->btn_prev), next_verse > 1);
    g_free (text);
  } else {
    // Se retornar nulo, provavelmente o capítulo acabou
    gtk_widget_set_sensitive (GTK_WIDGET (button), FALSE);
  }
}

static void
bible_tabpage_noteverse_class_init (BibleTabPageNoteVerseClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->set_property = bible_tabpage_noteverse_set_property;
  object_class->get_property = bible_tabpage_noteverse_get_property;
  object_class->dispose = bible_tabpage_noteverse_dispose;

  // Instala a propriedade "version" no sistema de tipos GObject
  properties[PROP_VERSION] =
    g_param_spec_object ("version",
                         "Version",
                         "The bible version object associated with this tab",
                         BIBLE_TYPE_VERSION,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  // Define o template baseado em GtkBox
  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-tabpage-noteverse.ui");

  // Vincula os filhos do XML
  gtk_widget_class_bind_template_child (widget_class, BibleTabPageNoteVerse, verse_text);
  gtk_widget_class_bind_template_child (widget_class, BibleTabPageNoteVerse, btn_prev);
  gtk_widget_class_bind_template_child (widget_class, BibleTabPageNoteVerse, btn_next);
}

static void
bible_tabpage_noteverse_init (BibleTabPageNoteVerse *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
  gtk_widget_remove_css_class (GTK_WIDGET (self->verse_text), "view");

  self->tab_page = NULL;

  // Conecta os sinais dos botões de paginação incremental
  g_signal_connect (self->btn_prev, "clicked", G_CALLBACK (on_btn_prev_clicked), self);
  g_signal_connect (self->btn_next, "clicked", G_CALLBACK (on_btn_next_clicked), self);
}

/* SETTERS E GETTERS */

void
bible_tabpage_noteverse_set_version (BibleTabPageNoteVerse *self, Version *version)
{
  g_return_if_fail (BIBLE_IS_TABPAGE_NOTEVERSE (self));
  // Aceita valores NULL para segurança, mas se houver dado valida se bate com o tipo correto
  g_return_if_fail (version == NULL || G_TYPE_CHECK_INSTANCE_TYPE (version, BIBLE_TYPE_VERSION));

  if (self->version == version)
    return;

  // Realiza a troca incremental de ponteiros de forma limpa (GObject Reference Counting)
  if (self->version)
    g_object_unref (self->version);

  if (version)
    self->version = g_object_ref (version);
  else
    self->version = NULL;

  // Notifica o sistema de que a propriedade mudou (útil se você usar GBinding futuramente)
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VERSION]);
}

Version *
bible_tabpage_noteverse_get_version (BibleTabPageNoteVerse *self)
{
  g_return_val_if_fail (BIBLE_IS_TABPAGE_NOTEVERSE (self), NULL);
  return self->version;
}

void
bible_tabpage_noteverse_set_text (BibleTabPageNoteVerse *self, const gchar *text)
{
  GtkTextBuffer *buffer = gtk_text_view_get_buffer (self->verse_text);
  GtkTextIter start;
  gtk_text_buffer_set_text (buffer, "", 0);
  gtk_text_buffer_get_start_iter (buffer, &start);

  gtk_text_buffer_insert_markup (buffer, &start, text, -1);
}

// Adiciona texto no final (para o próximo versículo)
void
bible_tabpage_noteverse_append_text (BibleTabPageNoteVerse *self, const gchar *text)
{
  GtkTextBuffer *buffer = gtk_text_view_get_buffer (self->verse_text);
  GtkTextIter end;
  gtk_text_buffer_get_end_iter (buffer, &end);
  gtk_text_buffer_insert (buffer, &end, "\n\n", -1);
  gtk_text_buffer_insert_markup (buffer, &end, text, -1);
}

// Adiciona texto no início (para o versículo anterior)
void
bible_tabpage_noteverse_prepend_text (BibleTabPageNoteVerse *self, const gchar *text)
{
  GtkTextBuffer *buffer = gtk_text_view_get_buffer (self->verse_text);
  GtkTextIter start;
  gtk_text_buffer_get_start_iter (buffer, &start);

  // Insere o texto e uma quebra de linha no início
  gtk_text_buffer_insert_markup (buffer, &start, text, -1);
  gtk_text_buffer_insert (buffer, &start, "\n\n", -1);
}

BibleTabPageNoteVerse*
bible_tabpage_noteverse_new_with_version (guint bNumber, guint cNumber, guint vNumber, Version *version)
{
  BibleTabPageNoteVerse* self = g_object_new (BIBLE_TYPE_TABPAGE_NOTEVERSE, NULL);
  g_autofree gchar *initial_text = NULL;

  self->book_number = bNumber;
  self->chapter_number = cNumber;
  self->min_verse = vNumber;
  self->max_verse = vNumber;

  bible_tabpage_noteverse_set_version (self, version);

  initial_text = load_verse_text_from_db (self, vNumber);
  if (initial_text) {
    bible_tabpage_noteverse_set_text (self, initial_text);
  }

  return self;
}

BibleTabPageNoteVerse*
bible_tabpage_noteverse_new (guint bNumber, guint cNumber, guint vNumber, guint version_id)
{
  BibleTabPageNoteVerse* self;
  Version *v;

  v = bible_version_new ();
  bible_version_set_id (v, version_id);

  g_orm_models_read ( G_ORM_MODELS(v), tools_context_get_default() );

  self = bible_tabpage_noteverse_new_with_version (bNumber, cNumber, vNumber, v);

  g_object_unref (v);

  return self;
}

AdwTabPage*
bible_tabpage_noteverse_get_tab_page (BibleTabPageNoteVerse* self, AdwTabView *tab_view)
{
  g_return_val_if_fail (self!=NULL, NULL);
  g_return_val_if_fail (self->version!=NULL, NULL);

  if (!self->tab_page){
    self->tab_page = adw_tab_view_append (tab_view, GTK_WIDGET (self));
    adw_tab_page_set_title (self->tab_page, bible_version_get_version (self->version) );
  }
  return self->tab_page;
}
