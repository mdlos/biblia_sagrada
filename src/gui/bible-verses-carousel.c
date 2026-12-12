/* bible-verses-carousel.c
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

#include "bible-verses-carousel.h"
#include "bible-verses-slyde.h"

#include "../models/bibleBook.h"
#include "../models/bibleVerse.h"

#include "../tools/tools_locale.h"

#include "bible-window.h"

struct _BibleVersesCarousel
{
  GObject parent_instance;
  GOrmContext *context;

  Book *book;

  guint iprepend;
  guint iappend;
  guint limit;

  AdwCarousel *widget;
  GtkLabel    *label_title;

  gint atual_chapter;
  gint last_position;
};

static void
on_carousel_position_changed (GObject *object, GParamSpec *pspec, gpointer user_data);

G_DEFINE_FINAL_TYPE (BibleVersesCarousel, bible_verses_carousel, G_TYPE_OBJECT)
// FIXME precisamos definir como Widget, porque a destruição não acontece e a memora fica com vazamento

static void
bible_verses_carousel_class_init (BibleVersesCarouselClass *klass)
{}

static void
bible_verses_carousel_init (BibleVersesCarousel *self)
{
  self->widget = ADW_CAROUSEL(adw_carousel_new ());
  g_signal_connect (self->widget, "notify::position", G_CALLBACK (on_carousel_position_changed), self);
  self->book = NULL;
}

BibleVersesCarousel*
bible_verses_carousel_new (Book *book, guint chapter, guint verse, GOrmContext *context){
  BibleVersesCarousel *carousel = g_object_new (BIBLE_TYPE_VERSES_CAROUSEL,
	                                             NULL);
  GError *error = NULL;
  carousel->context = context;
  carousel->limit = bible_book_get_cCount (book, &error, context);
  carousel->iappend = chapter;
  carousel->iprepend = chapter;
  carousel->book = book;//TODO bible_verses_carousel_set_book (carousel, book);
  carousel->atual_chapter = (gint) chapter;
  if (carousel->limit==1){
    adw_carousel_append (ADW_CAROUSEL (carousel->widget), bible_verses_carousel_create_slyde_by_verse (carousel, chapter, verse, context));
  }else if (carousel->limit==2){
    adw_carousel_append (ADW_CAROUSEL (carousel->widget), bible_verses_carousel_create_slyde_by_verse (carousel, 1, verse, context));
    adw_carousel_append (ADW_CAROUSEL (carousel->widget), bible_verses_carousel_create_slyde_by_verse (carousel, 2, verse, context));
  }else if (carousel->limit>=3){
    adw_carousel_append (ADW_CAROUSEL (carousel->widget), bible_verses_carousel_create_slyde_by_verse (carousel, chapter, verse, context));
    if (chapter == 1){
      bible_verses_carousel_append (carousel);
      bible_verses_carousel_append (carousel);
    }else if (chapter == carousel->limit){
      bible_verses_carousel_prepend (carousel);
      bible_verses_carousel_prepend (carousel);
    }else{
      bible_verses_carousel_prepend (carousel);
      bible_verses_carousel_append (carousel);
    }
  }
  return carousel;
}

void
bible_verses_carousel_append (BibleVersesCarousel *carousel){
  g_return_if_fail (carousel!=NULL);
  if (carousel->limit == carousel->iappend)
    return;
  carousel->iappend+=1;
  adw_carousel_append (ADW_CAROUSEL (carousel->widget), bible_verses_carousel_create_slyde_by_verse (carousel, carousel->iappend, 0, carousel->context));
}

void
bible_verses_carousel_prepend (BibleVersesCarousel *carousel){
  g_return_if_fail (carousel!=NULL);
  if (carousel->iprepend == 1)
    return;
  carousel->iprepend-=1;
  //carousel->atual_chapter-=1;
  adw_carousel_prepend (ADW_CAROUSEL (carousel->widget), bible_verses_carousel_create_slyde_by_verse (carousel, carousel->iprepend, 0, carousel->context));
}

GtkWidget*
bible_verses_carousel_create_slyde_by_verse (BibleVersesCarousel *carousel, guint chapter, guint verse, GOrmContext *context){
  BibleVersesSlyde *slyde = bible_verses_slyde_new (carousel, chapter, verse);
  return GTK_WIDGET(slyde);
}

void
bible_verses_carousel_action_next (BibleVersesCarousel *carousel)
{
  AdwCarousel *adw_carousel = ADW_CAROUSEL (carousel->widget);

  guint current_page;

  //carousel->atual_chapter += 1;

  bible_verses_carousel_append (carousel);
  // Pega o slide atual baseado no botão que foi clicado
  //GtkWidget *slyde_atual = gtk_widget_get_ancestor (GTK_WIDGET (button), GTK_TYPE_BOX); // "slyde" no seu UI

  current_page = (guint) (adw_carousel_get_position (adw_carousel) + 1.5);
  adw_carousel_scroll_to (adw_carousel, adw_carousel_get_nth_page (adw_carousel, current_page), TRUE);
 /*
  if (slyde_atual != NULL) {
    GtkWidget *proximo_slyde = gtk_widget_get_next_sibling (slyde_atual);
    if (proximo_slyde != NULL) {
      adw_carousel_scroll_to (adw_carousel, proximo_slyde, TRUE);
    }
  }
  */
}

void
bible_verses_carousel_action_previus (BibleVersesCarousel *carousel)
{
  AdwCarousel *adw_carousel = ADW_CAROUSEL (carousel->widget);

  guint current_page;

  //carousel->atual_chapter -= 1;

  bible_verses_carousel_prepend (carousel);

  current_page = (guint) (adw_carousel_get_position (adw_carousel) - 0.5);
  adw_carousel_scroll_to (adw_carousel, adw_carousel_get_nth_page (adw_carousel, current_page), TRUE);
  /*
  GtkWidget *slyde_atual = gtk_widget_get_ancestor (GTK_WIDGET (button), GTK_TYPE_BOX);

  if (slyde_atual != NULL) {
    GtkWidget *slyde_anterior = gtk_widget_get_prev_sibling (slyde_atual);
    if (slyde_anterior != NULL) {
      adw_carousel_scroll_to (adw_carousel, slyde_anterior, TRUE);
    }
  }
  */
}

Book*
bible_verses_carousel_get_book (BibleVersesCarousel *carousel)
{
  g_return_val_if_fail (carousel!=NULL, NULL);
  return carousel->book;
}

GOrmContext*
bible_verses_carousel_get_context (BibleVersesCarousel *carousel)
{
  g_return_val_if_fail (carousel!=NULL, NULL);
  return carousel->context;
}

guint
bible_verses_carousel_get_limit (BibleVersesCarousel *carousel)
{
  g_return_val_if_fail (carousel!=NULL, 0);
  return carousel->limit;
}

GtkWidget*
bible_verses_carousel_get_widget (BibleVersesCarousel *carousel)
{
  g_return_val_if_fail (carousel!=NULL, NULL);
  return GTK_WIDGET(carousel->widget);
}

static void
on_carousel_position_changed (GObject *object, GParamSpec *pspec, gpointer user_data)
{
  BibleVersesCarousel *carousel = BIBLE_CAROUSEL (user_data);
  BibleWindow *win;// = BIBLE_WINDOW (gtk_widget_get_root ( GTK_WIDGET(carousel->widget) ));
  BibleAudioBook *audiobook;// = bible_window_get_audiobook (win);
  BibleVersesSlyde *slyde;

  // Obtém a posição fracionária atual (ex: 1.0 significa página 1, 1.5 significa transição)
  double position = adw_carousel_get_position (ADW_CAROUSEL (carousel->widget));
  guint items;

  if ( ((double)((int) position )) != position)
    return;

  if (carousel->last_position==((gint)position))
    return;

  items = carousel->iappend - carousel->iprepend;

  // Se o usuário está se aproximando do fim (ex: menos de 0.5 páginas para acabar)
  if (position >= (double)(items-3) - 0.5) {
    // Adiciona dinamicamente o próximo capítulo
    bible_verses_carousel_append (carousel);
  }

  // Se o usuário está se aproximando do início (ex: quase na primeira página carregada)
  if (position <= (double)(3) + 0.5) {
    // Adiciona dinamicamente o capítulo anterior
    bible_verses_carousel_prepend (carousel);
  }
#ifdef DEBUG
  g_print ("Items Carousel: %d, Position: %f\n", items, position);
#endif

  slyde = BIBLE_VERSES_SLYDE (adw_carousel_get_nth_page (ADW_CAROUSEL (carousel->widget), (guint)position));

  carousel->last_position = (gint)position;

  g_return_if_fail (BIBLE_IS_VERSES_SLYDE (slyde));

  if (carousel->atual_chapter==bible_verses_slyde_get_chapter (slyde))
    return;
  carousel->atual_chapter = bible_verses_slyde_get_chapter (slyde);

  win = BIBLE_WINDOW (gtk_widget_get_root ( GTK_WIDGET(carousel->widget) ));
  audiobook = bible_window_get_audiobook (win);
  bible_audio_book_set_chapter (audiobook, carousel->atual_chapter);
#ifdef DEBUG
  g_print ("Chapter: %d and Actual Position %d:\n",carousel->atual_chapter, (guint)(position));
#endif
}

void
bible_verses_carousel_set_book (BibleVersesCarousel *carousel, Book *book)
{
  if (carousel->book)
    g_object_unref(carousel->book);

  if (book)
    carousel->book = g_object_ref (book);
  else
    carousel->book = NULL;
}
