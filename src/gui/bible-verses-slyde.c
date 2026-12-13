/* bible-verses-slyde.c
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
#include "../tools/tools_locale.h"
#include "../tools/bible-module-plugin.h"

#include "bible-verses-slyde.h"
#include "bible-verses-carousel.h"

#include "../models/bibleBook.h"
#include "../models/bibleVerse.h"
#include "../models/bibleMark.h"

#include "bible-dialog-notes.h"
#include "bible-application.h"

#include <libpeas.h>

typedef enum
{
  SLYDE_POINTER_NORMAL,
  SLYDE_POINTER_MARK,
  SLYDE_POINTER_MARK_DROP,
  SLYDE_POINTER_DRAG,
  SLYDE_POINTER_SHARED
} BibleVersesSlydeMode;

struct _BibleVersesSlyde
{
  GtkBox parent_instance;
  BibleVersesCarousel *carousel;

  BibleVersesSlydeMode mode;

  GtkTextView *verse_text;
  GtkLabel    *label_title;
  GtkButton   *btn_next;
  GtkButton   *btn_prev;
  GtkWidget   *popover;       // Para gerenciar o menu flutuante ativo
  GtkButton   *btn_toggle_edit;
  GtkButton   *btn_tool_highlight;
  GtkButton   *btn_tool_erase;
  GtkButton   *btn_tool_select;
  GtkButton   *btn_tool_drag;
  GtkBox      *box_edit_tools;
  GtkRevealer *revealer_edit_tools;
  GtkButton *btn_reader_prefs;
  GtkRevealer *btn_zoom_out;
  GtkRevealer *btn_zoom_normal;
  GtkRevealer *btn_zoom_in;
  AdwClampScrollable  *verse_clamp;
  GtkScrolledWindow   *scrolled_window;

  GtkGesture  *drag_gesture;
  GPtrArray   *verses;
  guint       chapter;
  guint       verse;
  gint        verse_atual; // Guarda qual versículo está selecionado

  guint id;
  gchar *font_family;
  gint  font_size;
  gchar *marker_color;

  GSettings *settings;
  GtkCssProvider *provider;
};

G_DEFINE_TYPE (BibleVersesSlyde, bible_verses_slyde, GTK_TYPE_BOX)

enum {
  PROP_0,
  PROP_CHAPTER,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

static void _plugin_setup_textview_menu (BibleVersesSlyde *self);

static void
_update_display_css_font (BibleVersesSlyde *self, guint id, gchar *font_family, guint font_size);

static void
on_click_text_verse (GtkGestureClick *gesture, gint n_press, gdouble x, gdouble y, gpointer user_data);

static void
on_btn_prev_clicked (GtkButton *button, gpointer user_data);

static void
on_btn_next_clicked (GtkButton *button, gpointer user_data);

static void
on_btn_zoom_out_clicked (GtkButton *btn, gpointer user_data);
static void
on_btn_zoom_normal_clicked (GtkButton *btn, gpointer user_data);
static void
on_btn_zoom_in_clicked (GtkButton *btn, gpointer user_data);

static void
on_btn_toggle_edit_clicked (GtkButton *btn, gpointer user_data);

static void on_btn_tool_select_clicked (GtkButton *btn, gpointer user_data);

static void
on_btn_tool_highlight_clicked (GtkButton *btn, gpointer user_data);

static void
on_btn_tool_erase_clicked (GtkButton *btn, gpointer user_data);

static void
on_btn_tool_drag_clicked (GtkButton *btn, gpointer user_data);

static void on_text_drag_begin (GtkGestureDrag *gesture, gdouble start_x, gdouble start_y, gpointer user_data);
static void on_text_drag_update(GtkGestureDrag *gesture, gdouble offset_x, gdouble offset_y, gpointer user_data);
static void on_text_drag_end   (GtkGestureDrag *gesture, gdouble offset_x, gdouble offset_y, gpointer user_data);

static void update_editor_font(GSettings *settings, gchar *key, gpointer user_data);

static void update_editor_format (GSettings *settings, gchar *key, gpointer user_data);

static GdkCursor *
_create_cursor_with_icone (GtkWidget *widget, const gchar *icone, const gchar *cor_hex);


static void bible_verses_slyde_update_tagsmark (BibleVersesSlyde* slyde);

/*
static gboolean
on_frame_tick (GtkWidget     *widget,
               GdkFrameClock *frame_clock,
               gpointer       user_data)
{
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (widget);

  int current_width = gtk_widget_get_width (widget);

  if (current_width > 600) {
    int target_max_size = (int)(current_width * 0.75);
    g_message ("current_width: %d", current_width);

    // Só atualiza se o tamanho realmente mudou, evitando processamento extra
    if (adw_clamp_scrollable_get_maximum_size (self->verse_clamp) != target_max_size) {
      adw_clamp_scrollable_set_maximum_size (self->verse_clamp, target_max_size);
    }
  }

  return G_SOURCE_CONTINUE; // Continua monitorando nos próximos frames
}

static void
bible_verses_slyde_size_allocate (GtkWidget *widget,
                                  int        width,
                                  int        height,
                                  int        baseline)
{
  // 1. Chame OBRIGATORIAMENTE a classe pai (GtkBox) primeiro.
  // Isso faz com que o layout manager calcule e monte os filhos do seu XML na tela.
  GTK_WIDGET_CLASS (bible_verses_slyde_parent_class)->size_allocate (widget, width, height, baseline);

  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (widget);

  // 2. Agora o widget está montado e "width" contém a largura física real do seu slide!
  if (width > 600) {
    int target_max_size = (int)(width * 0.75);

    // 3. Altere o clamp apenas se o valor for diferente (evita loops na renderização)
    if (adw_clamp_scrollable_get_maximum_size (self->verse_clamp) != target_max_size) {
      adw_clamp_scrollable_set_maximum_size (self->verse_clamp, target_max_size);
    }
  }
}

static void
bible_verses_slyde_measure (GtkWidget      *widget,
                            GtkOrientation  orientation,
                            int             for_size,
                            int            *minimum,
                            int            *natural,
                            int            *minimum_baseline,
                            int            *natural_baseline)
{
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (widget);

  GTK_WIDGET_CLASS (bible_verses_slyde_parent_class)->measure (widget,
                                                               orientation,
                                                               for_size,
                                                               minimum,
                                                               natural,
                                                               minimum_baseline,
                                                               natural_baseline);

  g_message ("%d", for_size);
  // 2. Queremos interceptar apenas a medição horizontal (largura)
  if (orientation == GTK_ORIENTATION_HORIZONTAL) {
    // No GTK 4, o tamanho proposto ou atual que o pai oferece vem em 'for_size'
    // Se 'for_size' for -1, tentamos obter a largura atual alocada do widget
    int current_width = (for_size > 0) ? for_size : gtk_widget_get_width (widget);

    if (current_width > 600) {
      int target_max_size = (int)(current_width * 0.75);

      // LIMITADOR: Só atualiza se o tamanho na memória for diferente do calculado.
      // Isso impede que o GTK entre em loop infinito de medição.
      if (adw_clamp_scrollable_get_maximum_size (self->verse_clamp) != target_max_size) {
        adw_clamp_scrollable_set_maximum_size (self->verse_clamp, target_max_size);
      }
    }
  }
}
*/

/* GObject: Set Property (usado internamente por g_object_set) */
static void
bible_verses_slyde_set_property (GObject      *object,
                                guint         property_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (object);

  switch (property_id)
    {
    case PROP_CHAPTER:
      bible_verses_slyde_set_chapter (self, g_value_get_uint (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* GObject: Get Property (usado internamente por g_object_get) */
static void
bible_verses_slyde_get_property (GObject    *object,
                                guint       property_id,
                                GValue     *value,
                                GParamSpec *pspec)
{
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (object);

  switch (property_id)
    {
    case PROP_CHAPTER:
      g_value_set_uint (value, self->chapter);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_verses_slyde_finalize (GObject *object)
{
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (object);

  if (self->font_family)
    g_free (self->font_family);
  if (self->verses)
    g_ptr_array_unref (self->verses);

  g_object_unref (self->settings);

  if (self->provider)
    g_object_unref(self->provider);

  G_OBJECT_CLASS (bible_verses_slyde_parent_class)->finalize (object);
}

static void
bible_verses_slyde_dispose (GObject *object)
{
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (object);
  if (self->popover){
    gtk_widget_unparent(self->popover);
  }
  G_OBJECT_CLASS (bible_verses_slyde_parent_class)->dispose (object);
}

static void
bible_verses_slyde_class_init (BibleVersesSlydeClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = bible_verses_slyde_dispose;
  object_class->finalize = bible_verses_slyde_finalize;
  object_class->set_property = bible_verses_slyde_set_property;
  object_class->get_property = bible_verses_slyde_get_property;

  //widget_class->size_allocate = bible_verses_slyde_size_allocate;
  //widget_class->measure       = bible_verses_slyde_measure;

  properties[PROP_CHAPTER] =
    g_param_spec_uint ("chapter", "Chapter", "Chapter identifier",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-verses-slyde.ui");
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, scrolled_window);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, verse_clamp);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, verse_text);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, label_title);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_next);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_prev);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_toggle_edit);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, box_edit_tools);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_tool_highlight);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_tool_erase);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_tool_select);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_tool_drag);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, revealer_edit_tools);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_reader_prefs);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_zoom_out);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_zoom_normal);
  gtk_widget_class_bind_template_child (widget_class, BibleVersesSlyde, btn_zoom_in);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

#include "bible-reader-prefs.h"


static void
bible_verses_slyde_init (BibleVersesSlyde *self)
{
  GtkGesture *gesture;

  GtkIconTheme *theme = gtk_icon_theme_get_for_display(gdk_display_get_default());
  gtk_icon_theme_add_resource_path(theme, APPLICATION_PATH "icons/scalable/apps");

  gtk_widget_init_template (GTK_WIDGET (self));

  self->settings = g_settings_new (APPLICATION_ID);
  self->provider = NULL;

  self->mode = SLYDE_POINTER_NORMAL;
  self->id = g_random_int_range(1, 100);
  self->verses = NULL;

  gtk_text_view_set_wrap_mode (GTK_TEXT_VIEW (self->verse_text), GTK_WRAP_WORD);
  // gtk_text_view_set_pixels_inside_wrap (GTK_TEXT_VIEW (self->verse_text), 10);
  gtk_widget_remove_css_class (GTK_WIDGET(self->verse_text), "view");
  gtk_widget_set_name (GTK_WIDGET(self->verse_text), g_strdup_printf ("textview-%d", self->id) );

  gesture = gtk_gesture_click_new();
  gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(gesture), GDK_BUTTON_PRIMARY); // Clique esquerdo
  g_signal_connect(gesture, "pressed", G_CALLBACK(on_click_text_verse), self);
  gtk_widget_add_controller(GTK_WIDGET(self->verse_text), GTK_EVENT_CONTROLLER(gesture));

  gtk_text_view_set_editable (self->verse_text, FALSE);

  g_signal_connect_object (self->settings, "changed::font-family", G_CALLBACK(update_editor_font), self, 0);
  g_signal_connect_object (self->settings, "changed::font-size", G_CALLBACK(update_editor_font), self, 0);
  g_signal_connect_object (self->settings, "changed::justification", G_CALLBACK(update_editor_format), self->verse_text, 0);
  // g_signal_connect(self->settings, "changed::locale", G_CALLBACK(update_editor_format), self->verse_text);
  // TODO adicionar a mudança de locale...
  update_editor_font (self->settings, NULL, self);
  update_editor_format (self->settings, NULL, self->verse_text);

  // Crie o controlador de arrasto
  self->drag_gesture = gtk_gesture_drag_new();
  gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(self->drag_gesture), GTK_PHASE_CAPTURE);
  // Vincula ao TextView
  gtk_widget_add_controller(GTK_WIDGET(self->verse_text), GTK_EVENT_CONTROLLER(self->drag_gesture));

  // Conecta os sinais de atualização do arrasto
  g_signal_connect(self->drag_gesture, "drag-begin",  G_CALLBACK(on_text_drag_begin),  self);
  g_signal_connect(self->drag_gesture, "drag-update", G_CALLBACK(on_text_drag_update), self);
  g_signal_connect(self->drag_gesture, "drag-end",    G_CALLBACK(on_text_drag_end),    self);


  g_signal_connect (self->btn_next, "clicked", G_CALLBACK (on_btn_next_clicked), self);
  g_signal_connect (self->btn_prev, "clicked", G_CALLBACK (on_btn_prev_clicked), self);
  g_signal_connect (self->btn_toggle_edit, "clicked", G_CALLBACK (on_btn_toggle_edit_clicked), self);

  g_signal_connect (self->btn_tool_highlight, "clicked", G_CALLBACK (on_btn_tool_highlight_clicked), self);
  g_signal_connect (self->btn_tool_erase, "clicked", G_CALLBACK (on_btn_tool_erase_clicked), self);
  g_signal_connect (self->btn_tool_select, "clicked", G_CALLBACK (on_btn_tool_select_clicked), self);
  g_signal_connect (self->btn_tool_drag, "clicked", G_CALLBACK (on_btn_tool_drag_clicked), self);

  
  gtk_widget_add_css_class (GTK_WIDGET (self), "reader-themed-bg");
  load_reader_prefs_once ();
  apply_bible_paper_theme (global_reader_theme);
  g_signal_connect (self->btn_reader_prefs, "clicked", G_CALLBACK (on_btn_reader_prefs_clicked), self);
  g_signal_connect (self->scrolled_window, "edge-reached", G_CALLBACK (on_reader_edge_reached), self);
  g_signal_connect (self->btn_zoom_out, "clicked", G_CALLBACK (on_btn_zoom_out_clicked), self);
  g_signal_connect (self->btn_zoom_normal, "clicked", G_CALLBACK (on_btn_zoom_normal_clicked), self);
  g_signal_connect (self->btn_zoom_in, "clicked", G_CALLBACK (on_btn_zoom_in_clicked), self);

  // gtk_widget_add_tick_callback (GTK_WIDGET (self), on_frame_tick, NULL, NULL);
  _plugin_setup_textview_menu (self);
}


BibleVersesSlyde*
bible_verses_slyde_new (BibleVersesCarousel *carousel, guint chapter, guint verse)
{
  BibleVersesSlyde* self = g_object_new (BIBLE_TYPE_VERSES_SLYDE, NULL);

  self->verse = verse;

  bible_verses_slyde_set_carousel (self, carousel);// creio que tinha que parent...
  bible_verses_slyde_set_chapter (self, chapter);

  if (carousel)
    bible_verses_slyde_set_verses (self,
                                   bible_verse_search__in (tools_locale_get_version_default(),
                                                           bible_book_get_bNumber ( bible_verses_carousel_get_book(carousel) ),
                                                           chapter, bible_verses_carousel_get_context(carousel) ));

  return self;
}

static void
bible_verses_carousel_marktag_to_verse (GtkTextView *text_view, gint verse) {
  GtkTextBuffer *buffer = gtk_text_view_get_buffer (text_view);
  GtkTextIter start_iter, end_iter;
  GtkTextMark *start_mark, *end_mark;

  g_autofree gchar *tag_name = g_strdup_printf ("marktext_tag_%d", verse);

  // 2. Monta os nomes das marcas do versículo solicitado
  gchar *start_name = g_strdup_printf("verse_%d_start", verse);
  gchar *end_name = g_strdup_printf("verse_%d_end", verse);

  // 1. Limpa qualquer marca-texto que já esteja aplicado no documento inteiro
  gtk_text_buffer_get_bounds(buffer, &start_iter, &end_iter);
  gtk_text_buffer_remove_tag_by_name(buffer, tag_name, &start_iter, &end_iter);

  start_mark = gtk_text_buffer_get_mark(buffer, start_name);
  end_mark = gtk_text_buffer_get_mark(buffer, end_name);

  g_free(start_name);
  g_free(end_name);

  // 3. Se as marcas existirem, aplica o destaque e faz o scroll
  if (start_mark != NULL && end_mark != NULL) {
    // Converte as marcas em posições (iters) manipuláveis
    gtk_text_buffer_get_iter_at_mark(buffer, &start_iter, start_mark);
    gtk_text_buffer_get_iter_at_mark(buffer, &end_iter, end_mark);

    // Aplica o efeito "pincel" no intervalo do texto
    gtk_text_buffer_apply_tag_by_name(buffer, tag_name, &start_iter, &end_iter);
  }
}

static void
bible_verses_carousel_scroll_to_verse (GtkTextView *text_view, gint verse) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer (text_view);
    // 1. Recria o nome da marca que geramos no laço
    gchar *mark_name = g_strdup_printf("verse_%d_start", verse);

    // 2. Busca a marca no buffer pelo nome
    GtkTextMark *marca = gtk_text_buffer_get_mark(buffer, mark_name);
    g_free(mark_name);

    // 3. Se a marca existir, faz o scroll até ela
    if (marca != NULL) {
        gtk_text_view_scroll_to_mark(text_view,
                                     marca,
                                     0.0,    // Sem margem de borda
                                     TRUE,   // Ativa alinhamento personalizado
                                     0.0,    // Alinhamento horizontal (esquerda)
                                     0.5);   // Alinhamento vertical (meio da tela)
    }
}

// Callback chamada quando o usuário escolhe uma cor no menu flutuante
static void
to_select_cor (GtkButton *button, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (user_data);
  //GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(self->verse_text));

  // Pega a cor guardada no "nome" do botão clicado (ex: "yellow", "lightgreen", "lightblue")
  //const gchar *cor_escolhida = gtk_widget_get_name(GTK_WIDGET(button));
  const gchar *cor_escolhida = g_object_get_data(G_OBJECT(button), "cor-hex");

  GdkCursor *cursor_marcador = _create_cursor_with_icone (GTK_WIDGET(self->verse_text), "marker-symbolic", cor_escolhida);
  gtk_widget_set_cursor(GTK_WIDGET(self->verse_text), cursor_marcador);
  g_object_unref(cursor_marcador);

  self->mode = SLYDE_POINTER_MARK;
  self->marker_color = g_strdup (cor_escolhida);
  gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(self->verse_text), FALSE);

  // Fecha o menu flutuante após escolher
  gtk_popover_popdown(GTK_POPOVER(self->popover));
}

/*
// Função que monta e exibe o Popover de cores
static void
show_popover_cor_menu_rectangle (GtkTextView *text_view, GdkRectangle *rect, BibleVersesSlyde *self) {
  GtkWidget *box;

  // Lista de cores que você quer oferecer no pincel
  const gchar *cores[] = { "#FFFF80", "#AAFFAA", "#FFAAAA", "#80E6FF" }; // Amarelo, Verde, Vermelho, Azul (tons pastéis)

  if (self->popover != NULL) {
      gtk_widget_unparent(self->popover);
  }

  self->popover = gtk_popover_new();
  gtk_widget_set_parent(self->popover, GTK_WIDGET(text_view));

  // Aponta o popover exatamente para o retângulo atualizado pós-scroll
  gtk_popover_set_pointing_to(GTK_POPOVER(self->popover), rect);

  // (O restante do seu código que monta a box e os botões coloridos continua exatamente igual)
  box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_widget_set_margin_start(box, 6);
  gtk_widget_set_margin_end(box, 6);
  gtk_widget_set_margin_top(box, 6);
  gtk_widget_set_margin_bottom(box, 6);

  for (int i = 0; i < 4; i++) {
    GtkWidget *btn = gtk_button_new();
    // gtk_widget_set_name(btn, cores[i]); // Guarda a cor no nome do widget
    g_autofree gchar *btn_id = g_strdup_printf("cor-%d", i);
    gchar *css;
    GtkCssProvider *provider;
    gtk_widget_set_name(btn, btn_id);

    // 2. Criamos o CSS apontando diretamente para o ID usando '#'
    // Também guardamos o valor da cor em uma propriedade customizada do objeto para o callback usar depois
    g_object_set_data(G_OBJECT(btn), "cor-hex", (gpointer)cores[i]);

    // Dá uma forma visual quadrada e colorida para o botão usando CSS embutido
    css = g_strdup_printf("#%s { background-color: %s; min-width: 24px; min-height: 24px; border-radius: 4px; }", btn_id, cores[i]);
    provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string (provider, css);

    // No GTK4, adicionamos o provedor diretamente ao estilo do Widget usando o display atual
    gtk_style_context_add_provider_for_display(
      gdk_display_get_default(),
      GTK_STYLE_PROVIDER(provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );

    // Libera a memória dos objetos de estilo locais
    g_object_unref(provider);
    g_free(css);

    g_signal_connect(btn, "clicked", G_CALLBACK(to_select_cor), self);
    gtk_box_append(GTK_BOX(box), btn);
  }

  gtk_popover_set_child(GTK_POPOVER(self->popover), box);
  gtk_popover_popup(GTK_POPOVER(self->popover));
}
static void
show_popover_cor_menu (GtkTextView *text_view, gdouble x, gdouble y, BibleVersesSlyde *self) {
    // Se o popover já existir, destrói o anterior para não acumular na memória
    if (self->popover != NULL) {
        gtk_widget_unparent(self->popover);
    }

    // Cria o Popover preso ao TextView
    self->popover = gtk_popover_new();
    gtk_widget_set_parent(self->popover, GTK_WIDGET(text_view));

    // Define a posição exata onde o menu vai apontar (onde foi o clique)
    GdkRectangle rect = { (gint)x, (gint)y, 1, 1 };
    gtk_popover_set_pointing_to(GTK_POPOVER(self->popover), &rect);

    // Cria uma caixinha horizontal para colocar os botões de cores
    show_popover_cor_menu_rectangle (text_view, &rect, self );
}
*/
// Função auxiliar para descobrir o número do versículo com base em uma posição (iter)
static gint
search_verse_with_iter (GtkTextIter *iter_clique) {
    GtkTextIter iter_busca = *iter_clique;

    // Varre o texto para trás procurando a marca de início de algum versículo
    while (gtk_text_iter_backward_char(&iter_busca)) {
        GSList *marks = gtk_text_iter_get_marks(&iter_busca);
        for (GSList *l = marks; l != NULL; l = l->next) {
            GtkTextMark *mark = GTK_TEXT_MARK(l->data);
            const gchar *name = gtk_text_mark_get_name(mark);

            // Se achou uma marca que começa com "v_" e termina com "_inicio"
            if (name && g_str_has_prefix(name, "verse_") && g_str_has_suffix(name, "_start")) {
                int v_num;
                // Extrai o número do versículo de dentro da string "v_X_inicio"
                if (sscanf(name, "verse_%d_start", &v_num) == 1) {
                    g_slist_free(marks);
                    return v_num;
                }
            }
        }
        g_slist_free(marks);
    }
    return -1; // Não encontrou
}

// Callback chamada quando o usuário clica no GtkTextView
static void
on_click_text_verse (GtkGestureClick *gesture, gint n_press, gdouble x, gdouble y, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data); // Sua estrutura de dados
  GtkTextView *text_view = GTK_TEXT_VIEW(self->verse_text);

  GtkTextIter iter_clique;
  gint buffer_x, buffer_y;

  gint v_selecionado;

  if (self->mode == SLYDE_POINTER_DRAG){
    gtk_gesture_set_state(GTK_GESTURE(gesture), GTK_EVENT_SEQUENCE_DENIED);
    return;
  }
  if (self->mode != SLYDE_POINTER_MARK && self->mode != SLYDE_POINTER_MARK_DROP)
    return;

  // Converte as coordenadas da tela/janela para as coordenadas internas do buffer de texto
  gtk_text_view_window_to_buffer_coords (text_view, GTK_TEXT_WINDOW_TEXT, x, y, &buffer_x, &buffer_y);

  // Obtém o iter exato onde ocorreu o clique
  gtk_text_view_get_iter_at_location(text_view, &iter_clique, buffer_x, buffer_y);

  // Descobre qual versículo foi clicado
  v_selecionado = search_verse_with_iter (&iter_clique);

  // Guarda o versículo atual na sua estrutura para a troca de cores posterior
  self->verse_atual = v_selecionado;

  if (v_selecionado != -1) {
    if (self->mode == SLYDE_POINTER_MARK)
      bible_verses_slyde_insert_marker (self, v_selecionado);
    else if (self->mode == SLYDE_POINTER_MARK_DROP)
      bible_verses_slyde_drop_marker (self, v_selecionado);

/*
    // Exibe o menu flutuante na posição do clique
    start_name = g_strdup_printf("verse_%d_start", v_selecionado);
    start_mark = gtk_text_buffer_get_mark(buffer, start_name);
    g_free(start_name);

    if (start_mark != NULL) {
      GtkTextIter iter_atualizado;
      GdkRectangle rect_texto;
      GdkRectangle rect_final;

      // Pega a nova posição do texto após o scroll acontecer
      gtk_text_buffer_get_iter_at_mark(buffer, &iter_atualizado, start_mark);
      gtk_text_view_get_iter_location(text_view, &iter_atualizado, &rect_texto);

      // Converte a coordenada geométrica do buffer para a janela de exibição
      gtk_text_view_buffer_to_window_coords(text_view, GTK_TEXT_WINDOW_TEXT,
                                           rect_texto.x, rect_texto.y,
                                           &rect_texto.x, &rect_texto.y);

      // 3. Monta o retângulo final combinando os dados:
      rect_final.x = (gint)x;          // PRESERVA o X original do clique do usuário
      rect_final.y = rect_texto.y;     // ALTERA o Y para a nova altura pós-scroll
      rect_final.width = 1;            // Largura pontual no local do clique
      rect_final.height = rect_texto.height; // Utiliza a altura real da linha do texto

      // 4. Abre o menu na posição combinada
      show_popover_cor_menu_rectangle (text_view, &rect_final, self);
    }
*/
  }
}


static void
on_btn_next_clicked (GtkButton *button, gpointer user_data)
{
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  bible_verses_carousel_action_next (self->carousel);
}

static void
on_btn_prev_clicked (GtkButton *button, gpointer user_data)
{
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  bible_verses_carousel_action_previus (self->carousel);
}

static void
on_btn_zoom_in_clicked(GtkButton *btn, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  int current_width = gtk_widget_get_width ( GTK_WIDGET(gtk_widget_get_root (GTK_WIDGET(btn))) );

  self->font_size += 2; // aumenta de 2 em 2 pontos
  _update_display_css_font (self, self->id, self->font_family,  self->font_size);

  if (current_width > 600) {
    int target_max_size = (int)(current_width * 0.90);

    // Só atualiza se o tamanho realmente mudou, evitando processamento extra
    if (adw_clamp_scrollable_get_maximum_size (self->verse_clamp) != target_max_size) {
      adw_clamp_scrollable_set_maximum_size (self->verse_clamp, target_max_size);
    }
  }
}

static void
on_btn_zoom_out_clicked(GtkButton *btn, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  int current_width = gtk_widget_get_width ( GTK_WIDGET(gtk_widget_get_root (GTK_WIDGET(btn))) );

  self->font_size -= 2; // diminui de 2 em 2 pontos
  _update_display_css_font (self, self->id, self->font_family, self->font_size);

  if (current_width > 600) {
    int target_max_size = (int)(current_width * 0.75);

    // Só atualiza se o tamanho realmente mudou, evitando processamento extra
    if (adw_clamp_scrollable_get_maximum_size (self->verse_clamp) != target_max_size) {
      adw_clamp_scrollable_set_maximum_size (self->verse_clamp, target_max_size);
    }
  }
}

static void
on_btn_zoom_normal_clicked(GtkButton *btn, gpointer user_data) {
  GSettings *settings = g_settings_new (APPLICATION_ID);
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);
  self->font_size = 16; // retorna ao tamanho ideal de leitura
  update_editor_font (settings, NULL, self);
}


static void
on_btn_toggle_edit_clicked (GtkButton *btn, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  // Verifica se o Revealer está atualmente mostrando o filho (animado ou aberto)
  gboolean is_revealer = gtk_revealer_get_reveal_child(GTK_REVEALER(self->revealer_edit_tools));

  if (is_revealer) {
    // Se estava aberto, inicia a animação de fechamento
    gtk_revealer_set_reveal_child(GTK_REVEALER(self->revealer_edit_tools), FALSE);

    // Atualiza a aparência do botão mestre
    gtk_button_set_icon_name(btn, "document-edit-symbolic");
    gtk_widget_remove_css_class(GTK_WIDGET(btn), "destructive-action");
    gtk_widget_add_css_class(GTK_WIDGET(btn), "suggested-action");
  } else {
    // Se estava fechado, inicia a animação de abertura
    gtk_revealer_set_reveal_child(GTK_REVEALER(self->revealer_edit_tools), TRUE);

    // Atualiza a aparência do botão mestre
    gtk_button_set_icon_name(btn, "window-close-symbolic");
    gtk_widget_remove_css_class(GTK_WIDGET(btn), "suggested-action");
    gtk_widget_add_css_class(GTK_WIDGET(btn), "destructive-action");
  }
}

static void
on_btn_tool_select_clicked(GtkButton *btn, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  // 1. Define o modo para NORMAL (Seleção de texto padrão do sistema)
  self->mode = SLYDE_POINTER_NORMAL;

  gtk_widget_set_cursor(GTK_WIDGET(self->verse_text), NULL);

  // 2. Restaura o comportamento nativo do TextView
  gtk_text_view_set_editable(GTK_TEXT_VIEW(self->verse_text), FALSE);
  gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(self->verse_text), TRUE);

  // Desativa a exclusividade do gesto de arrasto para a seleção nativa voltar a funcionar
  gtk_gesture_single_set_exclusive(GTK_GESTURE_SINGLE(self->drag_gesture), FALSE);

  // 3. Restaura o ponteiro padrão do mouse para o formato de texto ("text")
  gtk_widget_set_cursor_from_name(GTK_WIDGET(self->verse_text), "text");

  // 4. Gerencia o feedback visual dos botões (Ativa este e desativa os outros)
  //gtk_widget_add_css_class(GTK_WIDGET(btn), "suggested-action");
  //gtk_widget_remove_css_class(GTK_WIDGET(self->btn_tool_drag), "suggested-action");
  //gtk_widget_remove_css_class(GTK_WIDGET(self->btn_tool_highlight), "suggested-action");
}

static void
on_btn_tool_highlight_clicked (GtkButton *button, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);
  GtkWidget *box;

  // Lista de cores que você quer oferecer no pincel
  const gchar *cores[] = { "#FFFF80", "#AAFFAA", "#FFAAAA", "#80E6FF" }; // Amarelo, Verde, Vermelho, Azul (tons pastéis)

  if (self->popover != NULL) {
      gtk_widget_unparent(self->popover);
  }

  // Cria o Popover preso diretamente ao BOTÃO do pincel
  self->popover = gtk_popover_new();
  gtk_widget_set_parent(self->popover, GTK_WIDGET(button));

  // O menu vai abrir apontando diretamente para o botão, sem precisar de GdkRectangle manual
  gtk_popover_set_position(GTK_POPOVER(self->popover), GTK_POS_TOP); // Abre para cima do botão

  box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_widget_set_margin_start(box, 6);
  gtk_widget_set_margin_end(box, 6);
  gtk_widget_set_margin_top(box, 6);
  gtk_widget_set_margin_bottom(box, 6);

  for (int i = 0; i < 4; i++) {
    GtkWidget *btn = gtk_button_new();
    // gtk_widget_set_name(btn, cores[i]); // Guarda a cor no nome do widget
    g_autofree gchar *btn_id = g_strdup_printf("cor-%d", i);
    gchar *css;
    GtkCssProvider *provider;
    gtk_widget_set_name(btn, btn_id);

    // 2. Criamos o CSS apontando diretamente para o ID usando '#'
    // Também guardamos o valor da cor em uma propriedade customizada do objeto para o callback usar depois
    g_object_set_data(G_OBJECT(btn), "cor-hex", (gpointer)cores[i]);

    // Dá uma forma visual quadrada e colorida para o botão usando CSS embutido
    css = g_strdup_printf("#%s { background-color: %s; min-width: 24px; min-height: 24px; border-radius: 4px; }", btn_id, cores[i]);
    provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string (provider, css);

    // No GTK4, adicionamos o provedor diretamente ao estilo do Widget usando o display atual
    gtk_style_context_add_provider_for_display(
      gdk_display_get_default(),
      GTK_STYLE_PROVIDER(provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );

    // Libera a memória dos objetos de estilo locais
    g_object_unref(provider);
    g_free(css);

    g_signal_connect(btn, "clicked", G_CALLBACK(to_select_cor), self);
    gtk_box_append(GTK_BOX(box), btn);
  }

  gtk_popover_set_child(GTK_POPOVER(self->popover), box);
  gtk_popover_popup(GTK_POPOVER(self->popover));
}

static void
on_btn_tool_erase_clicked (GtkButton *btn, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  GdkCursor *cursor_marcador = _create_cursor_with_icone (GTK_WIDGET(self->verse_text), "eraser-symbolic", NULL);
  gtk_widget_set_cursor(GTK_WIDGET(self->verse_text), cursor_marcador);
  g_object_unref(cursor_marcador);

  self->mode = SLYDE_POINTER_MARK_DROP;
  gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(self->verse_text), FALSE);
}

static void
on_btn_tool_drag_clicked(GtkButton *btn, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  if (! (self->mode == SLYDE_POINTER_DRAG)) {
    self->mode = SLYDE_POINTER_DRAG;
    // MODO ARRASTAR: Desativa seleção de texto e oculta o cursor de digitação
    //gtk_text_view_set_editable(GTK_TEXT_VIEW(self->verse_text), FALSE);
    // gtk_text_view_set_selectable (GTK_TEXT_VIEW(self->verse_text), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(self->verse_text), FALSE);
    gtk_gesture_single_set_exclusive(GTK_GESTURE_SINGLE(self->drag_gesture), TRUE);

    // Altera o cursor visual do ponteiro do mouse para a Mãozinha ("grab")
    gtk_widget_set_cursor_from_name(GTK_WIDGET(self->verse_text), "grab");

    // Opcional: Destaca visualmente o botão adicionando uma classe CSS ativa
    //gtk_widget_add_css_class(GTK_WIDGET(btn), "suggested-action");
  } else {
    self->mode = SLYDE_POINTER_NORMAL;
    // MODO NORMAL: Devolve o controle de seleção comum
    //gtk_text_view_set_editable(GTK_TEXT_VIEW(self->verse_text), TRUE);
    gtk_gesture_single_set_exclusive(GTK_GESTURE_SINGLE(self->drag_gesture), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(self->verse_text), TRUE);

    // Restaura o ponteiro padrão de texto ("text")
    gtk_widget_set_cursor_from_name(GTK_WIDGET(self->verse_text), "text");

    //gtk_widget_remove_css_class(GTK_WIDGET(btn), "suggested-action");
  }
}


static void
on_text_drag_begin(GtkGestureDrag *gesture, gdouble start_x, gdouble start_y, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);
  GtkWidget *scrolled;
  if (self->mode != SLYDE_POINTER_DRAG) return; // se o modo arrastar estiver desligado, não faz nada

  gtk_gesture_set_state(GTK_GESTURE(gesture), GTK_EVENT_SEQUENCE_CLAIMED);
  gtk_widget_set_cursor_from_name(GTK_WIDGET(self->verse_text), "grabbing");
  // Encontra a janela de rolagem (ScrolledWindow) ancestral do TextView
  scrolled = gtk_widget_get_ancestor(GTK_WIDGET(self->verse_text), GTK_TYPE_SCROLLED_WINDOW);
  if (scrolled) {
    GtkAdjustment *v_adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scrolled));
    // Guarda a posição inicial do scroll antes do movimento começar usando os metadados do objeto
    g_object_set_data(G_OBJECT(gesture), "start-scroll-y", GINT_TO_POINTER((gint)gtk_adjustment_get_value(v_adj)));
  }
}

static void
on_text_drag_update(GtkGestureDrag *gesture, gdouble offset_x, gdouble offset_y, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);
  GtkWidget *scrolled;
  if (self->mode != SLYDE_POINTER_DRAG) return;

  gtk_gesture_set_state(GTK_GESTURE(gesture), GTK_EVENT_SEQUENCE_CLAIMED);

  scrolled = gtk_widget_get_ancestor(GTK_WIDGET(self->verse_text), GTK_TYPE_SCROLLED_WINDOW);
  if (scrolled) {
    GtkAdjustment *v_adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scrolled));
    gint start_y = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(gesture), "start-scroll-y"));

    // Calcula a nova posição (subtraímos o offset para arrastar o texto na direção natural da "mãozinha")
    gdouble novo_y = (gdouble)start_y - offset_y;

    // Aplica limites seguros para não quebrar as bordas do ajuste
    gdouble limite_superior = gtk_adjustment_get_upper(v_adj) - gtk_adjustment_get_page_size(v_adj);
    if (novo_y < gtk_adjustment_get_lower(v_adj)) novo_y = gtk_adjustment_get_lower(v_adj);
    if (novo_y > limite_superior) novo_y = limite_superior;

    gtk_adjustment_set_value(v_adj, novo_y);
  }
}

static void on_text_drag_end(GtkGestureDrag *gesture, gdouble offset_x, gdouble offset_y, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  // Se o modo arrastar continuar ativo, o cursor volta a ser a mão aberta esperando o próximo clique
  if (self->mode == SLYDE_POINTER_DRAG) {
    gtk_widget_set_cursor_from_name(GTK_WIDGET(self->verse_text), "grab");
  }
}

static void
on_btn_notes_clicked (GtkButton *btn, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);
  BibleDialogNotes *dialog;
  GError *error = NULL;
  guint64 verse = 0;
  gboolean success;

  g_return_if_fail (self!=NULL);

  success = g_ascii_string_to_unsigned (
      gtk_widget_get_name (GTK_WIDGET(btn) ),         // String original
      10,          // Base numérica (decimal)
      0,           // Valor mínimo aceito
      G_MAXUINT,   // Valor máximo aceito (limite do guint)
      &verse,      // Ponteiro para salvar o resultado
      &error       // Ponteiro para capturar erros
  );
  // g_message ("Book %s - Chapter %d:Verse %s", bible_book_get_bName ( bible_verses_carousel_get_book(self->carousel) ), self->chapter, gtk_widget_get_name (GTK_WIDGET(btn) ));

  if (!success)
    return;
  dialog = bible_dialog_notes_new ( bible_verses_carousel_get_book(self->carousel), self->chapter, (guint)verse, bible_verses_carousel_get_context (self->carousel));
  adw_dialog_present (ADW_DIALOG (dialog), GTK_WIDGET ( gtk_widget_get_root ( GTK_WIDGET(btn) ) ));
}

void
bible_verses_slyde_set_carousel (BibleVersesSlyde* slyde,  BibleVersesCarousel *carousel)
{
  g_return_if_fail (slyde!=NULL);
  //if (slyde->carousel)
  slyde->carousel = carousel;

  if (!slyde->chapter)
    return;

  if (bible_verses_carousel_get_limit (slyde->carousel) == slyde->chapter){
    gtk_widget_set_visible (GTK_WIDGET (slyde->btn_next), FALSE);
  }
  if (1 == slyde->chapter){
    gtk_widget_set_visible (GTK_WIDGET (slyde->btn_prev), FALSE);
  }
}

guint
bible_verses_slyde_get_chapter (BibleVersesSlyde* slyde)
{
  g_return_val_if_fail (slyde!=NULL, 0);
  return slyde->chapter;
}

void
bible_verses_slyde_set_chapter (BibleVersesSlyde* slyde,  guint chapter)
{
  g_return_if_fail (slyde!=NULL);

  if (chapter==slyde->chapter)
    return;

  slyde->chapter = chapter;

  if (!slyde->carousel)
    return;

  if (bible_verses_carousel_get_limit (slyde->carousel) == slyde->chapter){
    gtk_widget_set_visible (GTK_WIDGET (slyde->btn_next), FALSE);
  }
  if (1 == slyde->chapter){
    gtk_widget_set_visible (GTK_WIDGET (slyde->btn_prev), FALSE);
  }

  g_object_notify_by_pspec (G_OBJECT (slyde), properties[PROP_CHAPTER]);
}

void
bible_verses_slyde_set_verses (BibleVersesSlyde* slyde,  GPtrArray *verses)
{
  GtkTextBuffer *buffer;
  GtkTextIter iter;//, start;
  GtkTextChildAnchor *anchor;
  //GtkTextMark *mark;
  //GtkEventController *controller;
  //GtkTextTag *bold, *mono, *nobreaks;

  gchar *book_chapter;
  //GtkWidget *label_bc;
  g_autofree gchar* label_css = g_strdup_printf("label-verse-%d", slyde->id);

  g_return_if_fail (slyde!=NULL);

  if (slyde->verses)
    g_ptr_array_unref (slyde->verses);
  slyde->verses = verses;

  buffer = gtk_text_view_get_buffer (slyde->verse_text);

  gtk_text_buffer_create_tag (buffer, "mark_text_tag",
                              "background", "yellow",
                              "foreground", "black",
                              NULL);
  //bold = gtk_text_buffer_create_tag (buffer, NULL,
  //                                   "weight", PANGO_WEIGHT_BOLD,
  //                                   "scale", PANGO_SCALE_X_LARGE,
  //                                   NULL);
  //mono = gtk_text_buffer_create_tag (buffer, NULL,
  //                                   "family", "monospace",
  //                                   NULL);
  //nobreaks = gtk_text_buffer_create_tag (buffer, NULL,
  //                                       "allow-breaks", FALSE,
  //                                       NULL);

  gtk_text_buffer_set_text (buffer, "\0", 0);
  gtk_text_buffer_get_iter_at_offset (buffer, &iter, 0);
  gtk_text_buffer_begin_irreversible_action (buffer);

  book_chapter = g_strdup_printf ("%s %d", bible_book_get_bName ( bible_verses_carousel_get_book(slyde->carousel) ), slyde->chapter );
  gtk_label_set_text (slyde->label_title, book_chapter);
  //label_bc = gtk_label_new (book_chapter);
  //gtk_widget_add_css_class (label_bc, "title-1");
  g_free (book_chapter);

  //anchor = gtk_text_buffer_create_child_anchor (buffer, &iter);
  //gtk_text_view_add_child_at_anchor (slyde->verse_text, label_bc, anchor);
  //gtk_text_buffer_insert (buffer, &iter, "\0", -1);

  gtk_text_buffer_get_start_iter (buffer, &iter);
  for (guint i=0;i < slyde->verses->len;i++){
    Verse *verse_t = BIBLE_VERSE(g_ptr_array_index(slyde->verses, i));
    gint v_number = bible_verse_get_vNumber(verse_t);
    gchar *mark_name;
    gchar *end_mark_name;
    g_autofree gchar* label_nr = g_strdup_printf("%d", v_number);

    // 1. Cria o rótulo do número do versículo
    GtkWidget *child = gtk_label_new(label_nr);
    gtk_widget_set_margin_end (child, 10);
    gtk_widget_add_css_class (child, label_css);
    gtk_label_set_selectable(GTK_LABEL(child), FALSE);
    /*
.label-verse {font-size:12px;}
     */

    // 2. Adiciona a âncora do widget de número
    anchor = gtk_text_buffer_create_child_anchor(buffer, &iter);
    gtk_text_view_add_child_at_anchor(slyde->verse_text, child, anchor);

    // 3. CRIA O GTKTEXTMARK AQUI (Exatamente antes do texto do versículo)
    mark_name = g_strdup_printf("verse_%d_start", v_number);
    // Criamos a marca na posição atual do iter
    gtk_text_buffer_create_mark(buffer, mark_name, &iter, TRUE);
    g_free(mark_name);

    // 4. Insere o texto do versículo (a marca criada acima vai apontar para o início deste texto)
    gtk_text_buffer_insert_markup (buffer, &iter, bible_verse_get_vText(verse_t), -1);

    end_mark_name = g_strdup_printf("verse_%d_end", v_number);
    gtk_text_buffer_create_mark(buffer, end_mark_name, &iter, TRUE);
    g_free(end_mark_name);

    child = gtk_button_new_from_icon_name ("chat-bubble-text-symbolic");
    gtk_widget_set_name (child, label_nr);
    gtk_widget_add_css_class (child, "flat");
    gtk_widget_add_css_class (child, "warning");
    gtk_widget_add_css_class (child, "circular");
    // 2. Adiciona a âncora do widget de número
    anchor = gtk_text_buffer_create_child_anchor(buffer, &iter);
    gtk_text_view_add_child_at_anchor(slyde->verse_text, child, anchor);
    g_signal_connect(child, "clicked", G_CALLBACK(on_btn_notes_clicked), slyde);

    //TODO change with configure settings;
    if (slyde->verses->len != (i+1))
      gtk_text_buffer_insert(buffer, &iter, "\n\n", -1);
  }

  gtk_text_buffer_end_irreversible_action (buffer);
  // g_object_unref (builder);

  bible_verses_slyde_update_tagsmark (slyde);
  if (slyde->verse){
    bible_verses_carousel_scroll_to_verse (slyde->verse_text, slyde->verse);
    //bible_verses_carousel_marktag_to_verse (slyde->verse_text, slyde->verse);
  }
}

static void
_update_display_css_font (BibleVersesSlyde *self, guint id, gchar *font_family, guint font_size) {
  gchar *css;

  if (font_size < 12) font_size = 12;
  if (font_size > 48) font_size = 48;

  css = g_strdup_printf("#textview-%d { font-family: '%s'; font-size: %dpt; } .label-verse-%d {font-size:%dpt;}",
                        id, font_family, font_size, id, font_size-2);
#ifdef DEBUG
  g_message ("%s", css);
#endif

  if (self->provider)
    gtk_css_provider_load_from_string(self->provider, css);
  else{
    GdkDisplay *display = gdk_display_get_default();
    self->provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string(self->provider, css);
    gtk_style_context_add_provider_for_display(
        display,
        GTK_STYLE_PROVIDER(self->provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );
  }

  g_free(css);
}

static void
update_editor_font (GSettings *settings, gchar *key, gpointer user_data) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE(user_data);

  g_return_if_fail (self!=NULL);

  self->font_family = g_settings_get_string(settings, "font-family");
  self->font_size = g_settings_get_int(settings, "font-size");

  _update_display_css_font (self, self->id, self->font_family, self->font_size);

}


static void
update_editor_format (GSettings *settings, gchar *key, gpointer user_data) {
  gint justification = g_settings_get_int(settings, "justification");
  GtkTextView *text_view = GTK_TEXT_VIEW (user_data);

  gtk_text_view_set_justification (text_view, justification);
}

static void
bible_verses_slyde_update_tagsmark (BibleVersesSlyde* slyde){
  GtkTextBuffer* buffer;
  GPtrArray *marks;
  GError *error = NULL;

  g_return_if_fail (slyde!=NULL);
  g_return_if_fail (slyde->carousel!=NULL);

  marks = bible_mark_get_marks (bible_book_get_bNumber ( bible_verses_carousel_get_book(slyde->carousel)), slyde->chapter,
                                                        bible_verses_carousel_get_context(slyde->carousel), &error);

  if (error){
    g_warning ("UPDATE TAGS: %s", error->message);
    return;
  }

  buffer = gtk_text_view_get_buffer (slyde->verse_text);

  for (guint i=0;i < marks->len;i++){
    g_autoptr (Mark) mark = BIBLE_MARK (g_ptr_array_index (marks, i));
    g_autofree gchar* tag_name = g_strdup_printf ("marktext_tag_%d", bible_mark_get_vNumber (mark));

    gtk_text_buffer_create_tag (buffer, tag_name,
                                "background", bible_mark_get_color (mark),
                                "foreground", "black",
                                NULL);

    bible_verses_carousel_marktag_to_verse (slyde->verse_text, bible_mark_get_vNumber (mark) );
  }

}

void
bible_verses_slyde_insert_marker (BibleVersesSlyde* slyde, guint v_select)
{
  g_autoptr(Mark) mark = NULL;
  g_autofree gchar *tag_name = g_strdup_printf ("marktext_tag_%d", v_select);
  GtkTextBuffer *buffer = gtk_text_view_get_buffer(slyde->verse_text);
  //gchar *start_name;
  //GtkTextMark *start_mark;

  // Modifica dinamicamente a cor da propriedade "background" da sua GtkTextTag
  GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buffer);
  GtkTextTag *tag = gtk_text_tag_table_lookup(table, tag_name );

  g_autofree gchar* personal = g_settings_get_string (slyde->settings, "author");

  g_return_if_fail (slyde!=NULL);
  g_return_if_fail (slyde->carousel!=NULL);

  if (tag != NULL) {
    GError *error = NULL;
    g_object_set(tag, "background", slyde->marker_color, NULL);
    mark = bible_mark_new_with_search (bible_book_get_bNumber ( bible_verses_carousel_get_book(slyde->carousel)), slyde->chapter, v_select,
                                                      bible_verses_carousel_get_context(slyde->carousel), &error);
    if (error){
      g_warning ("%s", error->message);
      mark = bible_mark_new ();

      bible_mark_set_bNumber (mark, bible_book_get_bNumber ( bible_verses_carousel_get_book (slyde->carousel) ) );
      bible_mark_set_cNumber (mark, slyde->chapter);
      bible_mark_set_vNumber (mark, v_select);
      bible_mark_set_author_uid (mark, g_strdup(personal));
    }

    bible_mark_set_color (mark, slyde->marker_color);

    g_orm_models_save ( G_ORM_MODELS (mark), bible_verses_carousel_get_context (slyde->carousel));

    return;
  }

  mark = bible_mark_new ();

  bible_mark_set_bNumber (mark, bible_book_get_bNumber ( bible_verses_carousel_get_book (slyde->carousel) ) );
  bible_mark_set_cNumber (mark, slyde->chapter);
  bible_mark_set_vNumber (mark, v_select);
  bible_mark_set_author_uid (mark, g_strdup(personal));
  bible_mark_set_color (mark, slyde->marker_color);

  g_orm_models_save ( G_ORM_MODELS (mark), bible_verses_carousel_get_context (slyde->carousel));

  // Destaca visualmente o versículo clicado
  //bible_verses_carousel_scroll_to_verse (text_view, v_select);

  gtk_text_buffer_create_tag (buffer, tag_name,
                              "background", bible_mark_get_color (mark),
                              "foreground", "black",
                              NULL);

  bible_verses_carousel_marktag_to_verse (slyde->verse_text, v_select);
}


void
bible_verses_slyde_drop_marker (BibleVersesSlyde* slyde, guint v_select)
{
  GtkTextBuffer *buffer = gtk_text_view_get_buffer (slyde->verse_text);
  GtkTextIter start_iter, end_iter;
  GtkTextTagTable *table;
  GtkTextTag *tag;

  g_autofree gchar *tag_name = g_strdup_printf ("marktext_tag_%d", v_select);

  g_autoptr (Mark) mark = NULL;
  GError *error = NULL;

  g_return_if_fail (slyde!=NULL);
  g_return_if_fail (slyde->carousel!=NULL);

  // 3. Limpa qualquer marca-texto que já esteja aplicado no documento inteiro
  gtk_text_buffer_get_bounds(buffer, &start_iter, &end_iter);
  gtk_text_buffer_remove_tag_by_name (buffer, tag_name, &start_iter, &end_iter);

  table = gtk_text_buffer_get_tag_table(buffer);
  tag = gtk_text_tag_table_lookup (table, tag_name );

  if (tag!=NULL)
    gtk_text_tag_table_remove (table, tag);

  mark = bible_mark_new_with_search (bible_book_get_bNumber ( bible_verses_carousel_get_book(slyde->carousel)), slyde->chapter, v_select,
                                                      bible_verses_carousel_get_context(slyde->carousel), &error);

  if (error!=NULL)
    g_warning ("%s", error->message);

  if (!mark)
    return;

  g_orm_models_delete ( G_ORM_MODELS(mark), bible_verses_carousel_get_context(slyde->carousel));
}

static void
_plugin_setup_textview_menu (BibleVersesSlyde *self)
{
  BibleApplication *app = BIBLE_APPLICATION (g_application_get_default ());
  GListModel *plugins_model = bible_application_get_plugins_model (app);

  if (plugins_model != NULL)
    bible_module_plugin_setup_textview_menu (self->verse_text, plugins_model);
}

/*
static cairo_surface_t *
_surface_from_pixbuf (GdkPixbuf *pixbuf)
{
    cairo_surface_t *surface;
    cairo_t *cr;

    g_return_val_if_fail (GDK_IS_PIXBUF (pixbuf), NULL);

    surface = cairo_image_surface_create (gdk_pixbuf_get_has_alpha (pixbuf) ? CAIRO_FORMAT_ARGB32 : CAIRO_FORMAT_RGB24,
                                          gdk_pixbuf_get_width (pixbuf),
                                          gdk_pixbuf_get_height (pixbuf));
    cr = cairo_create (surface);

    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    gdk_cairo_set_source_pixbuf (cr, pixbuf, 0, 0);
    G_GNUC_END_IGNORE_DEPRECATIONS

    cairo_paint (cr);
    cairo_destroy (cr);

    return surface;
}
*/
static GdkCursor *
_create_cursor_with_icone (GtkWidget *widget, const gchar *icon_name, const gchar *cor_hex) {
  GError *error = NULL;
  GdkPixbuf *icon_pixbuf = NULL;

  GdkCursor *custom_cursor = NULL;

  // 1. Monta o caminho exato do recurso usando o APPLICATION_PATH do seu projeto
  g_autofree gchar *resource_path = g_strdup_printf(APPLICATION_PATH "icons/scalable/apps/%s.svg", icon_name);

  // 2. Carrega via GResource de forma síncrona diretamente em memória
  // Isso evita o uso de arquivos em disco e fura as restrições da sandbox do Flatpak
  //GInputStream *stream = g_resources_open_stream(resource_path, G_RESOURCE_LOOKUP_FLAGS_NONE, &error);

  //if (stream != NULL) {
  //    // gdk_pixbuf_new_from_stream está totalmente disponível no GTK4
  //    icon_pixbuf = gdk_pixbuf_new_from_stream(stream, NULL, &error);
  //    g_object_unref(stream);
  //}
  icon_pixbuf = gdk_pixbuf_new_from_resource (resource_path, &error);

  if (error != NULL || icon_pixbuf == NULL || cor_hex == NULL) {
    GtkSnapshot *snapshot;
    GskRenderNode *node;
    GskRenderer *renderer;
    GdkTexture *texture = NULL;

    GdkDisplay *display = gtk_widget_get_display(widget);
    GtkIconTheme *theme = gtk_icon_theme_get_for_display(display);

    // 2. Localiza o ícone "icon_name" no tema do sistema
    GtkIconPaintable *paintable = gtk_icon_theme_lookup_icon(
        theme,
        icon_name,
        NULL,
        24, // Tamanho do cursor em pixels
        1,  // Escala
        GTK_TEXT_DIR_NONE,
        0
    );

    g_warning("Falha ao carregar o ícone do cursor: %s", error ? error->message : "Erro desconhecido");
    g_clear_error(&error);

    if (paintable == NULL) {
        // Fallback clássico caso o ícone não exista no tema do usuário
        return gdk_cursor_new_from_name("crosshair", NULL);
    }

    // 3. Captura o conteúdo do ícone em um nó de renderização (Scene Graph)
    snapshot = gtk_snapshot_new();
    gdk_paintable_snapshot(GDK_PAINTABLE(paintable), snapshot, 24, 24);
    node = gtk_snapshot_free_to_node(snapshot);

    // 4. --- ABORDAGEM CORRETA GTK 4 ---
    // Usamos o próprio renderizador nativo da árvore de widgets para gerar a textura
    renderer = gtk_native_get_renderer(gtk_widget_get_native(widget));

    if (renderer != NULL && node != NULL) {
        // Define o viewport (retângulo delimitador) do tamanho do ícone
        graphene_rect_t viewport;
        graphene_rect_init(&viewport, 0, 0, 24, 24);

        // Renderiza o nó gráfico diretamente para uma textura utilizável na GPU
        texture = gsk_renderer_render_texture(renderer, node, &viewport);
    }

    if (texture != NULL) {
        // Cria o cursor com o hotspot na ponta do bico (canto inferior esquerdo: x=0, y=24)
        custom_cursor = gdk_cursor_new_from_texture(texture, 0, 23, NULL);
        g_object_unref(texture); // Libera o ref local da textura
    } else {
        // Fallback de segurança se falhar a renderização na GPU
        custom_cursor = gdk_cursor_new_from_name("crosshair", NULL);
    }

    // Libera a memória alocada das estruturas locais
    if (node) gsk_render_node_unref(node);
    g_object_unref(paintable);
  }else {
    int icon_width = gdk_pixbuf_get_width(icon_pixbuf);
    int icon_height = gdk_pixbuf_get_height(icon_pixbuf);

    // 3. Configuração geométrica do cursor com a bolinha colorida do Cairo (Raio de 4 pixels)
    int circle_radius = (cor_hex != NULL) ? 4 : 0;
    int total_width = icon_width + (2 * circle_radius);
    int total_height = icon_height + (2 * circle_radius);

    // Cria uma superfície Cairo limpa no formato padrão de cores ARGB32
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, total_width, total_height);
    cairo_t *cr = cairo_create(surface);

    // Define o ponto do clique (Hotspot)
    int hotspot_x = circle_radius;
    int hotspot_y = icon_height + circle_radius;

    guchar *pixels;
    int stride;
    GBytes *bytes;
    GdkTexture *combined_texture;

    // Se o usuário selecionou uma cor, desenha a bolinha na base do pincel
    if (cor_hex != NULL) {
      GdkRGBA color;
      if (!gdk_rgba_parse(&color, cor_hex)) {
        gdk_rgba_parse(&color, "#FFFF80"); // Cor padrão amarela se falhar
      }

      cairo_translate(cr, hotspot_x, hotspot_y);
      cairo_arc(cr, 0, 0, circle_radius, 0., 2 * M_PI);
      cairo_set_source_rgb(cr, color.red, color.green, color.blue);
      cairo_fill(cr);

      // Reposiciona para estampar o ícone por cima
      cairo_translate(cr, circle_radius, -circle_radius - icon_height);
    }

    // Desenha o ícone original carregado do Pixbuf na superfície do Cairo
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    gdk_cairo_set_source_pixbuf(cr, icon_pixbuf, 0, 0);
    G_GNUC_END_IGNORE_DEPRECATIONS
    cairo_paint(cr);

    cairo_surface_flush(surface);
    cairo_destroy(cr);

    // 4. --- MÁGICA DO GTK 4: CONVERSÃO REAL VIA TEXTURA DE MEMÓRIA ---
    // Extrai os bytes brutos da memória controlada pela nossa superfície Cairo
    pixels = cairo_image_surface_get_data(surface);
    stride = cairo_image_surface_get_stride(surface);

    // Encapsula esses bytes brutos diretamente em um objeto GdkTexture oficial do GTK 4
    bytes = g_bytes_new_static(pixels, stride * total_height);
    combined_texture = gdk_memory_texture_new(
        total_width,
        total_height,
        GDK_MEMORY_DEFAULT, // Mapeamento ARGB padrão nativo do Cairo
        bytes,
        stride
    );

    // 5. Cria o cursor final customizado
    // Ajustado para hotspot_y - 1 para respeitar o limite máximo da altura indexada em zero
    custom_cursor = gdk_cursor_new_from_texture(combined_texture, hotspot_x, hotspot_y - 1, NULL);

    // Limpeza profunda e segura de todas as alocações da RAM
    g_object_unref(combined_texture);
    g_bytes_unref(bytes);
    cairo_surface_destroy(surface);
    g_object_unref(icon_pixbuf);
  }
  return custom_cursor;
}
