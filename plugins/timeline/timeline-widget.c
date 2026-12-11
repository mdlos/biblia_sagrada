/* timeline-widget.c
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

#include "timeline-widget.h"

#include "models/biblePeriod.h"
#include "models/bibleEvent.h"
#include "models/biblePersonFunction.h"

#include <glib/gi18n.h>
#include <math.h>

typedef enum {
  HIT_ITEM_EVENT,
  HIT_ITEM_FUNCTION
} HitItemType;

typedef struct {
  HitItemType      type;
  graphene_rect_t  bounds;
  gpointer         model; /* Event* ou PersonFunction* */
} HitBox;

struct _BibleTimelineWidget {
  GtkWidget parent_instance;

  /* Dados carregados do ORM */
  GPtrArray *periods;   /* Period* */
  GPtrArray *events;    /* Event* */
  GPtrArray *functions; /* PersonFunction* */

  /* Estado da Câmera (Viewport) */
  gdouble center_year;      /* Ano no centro da tela */
  gdouble pixels_per_year;  /* Nível de zoom atual */

  /* Estado de Arrasto (Pan) */
  gdouble drag_start_center_year;

  /* Interatividade e Popover */
  GArray     *hit_boxes;    /* Array de HitBox desenhados no frame atual */
  GtkWidget  *popover;
  GtkWidget  *popover_title;
  GtkWidget  *popover_subtitle;
  GtkWidget  *popover_body;
};

G_DEFINE_FINAL_TYPE (BibleTimelineWidget, bible_timeline_widget, GTK_TYPE_WIDGET)

#define RULER_HEIGHT     44.0
#define LANE_HEIGHT      34.0
#define LANE_SPACING      6.0
#define MAX_LANES        16
#define MIN_ZOOM          0.08
#define MAX_ZOOM        120.0
#define DEFAULT_ZOOM      1.5
#define DEFAULT_YEAR   -500.0

/* =========================================================================
 * Utilitários de Conversão Matemática (Ano <-> Pixel) e Formatação
 * ========================================================================= */
static inline gdouble
year_to_x (BibleTimelineWidget *self, gdouble year, gdouble widget_width)
{
  return (widget_width / 2.0) + ((year - self->center_year) * self->pixels_per_year);
}

static inline gdouble
x_to_year (BibleTimelineWidget *self, gdouble x, gdouble widget_width)
{
  return self->center_year + ((x - (widget_width / 2.0)) / self->pixels_per_year);
}

static gchar *
format_year_label (gint year)
{
  if (year < 0)
    return g_strdup_printf (_("%d BC"), ABS (year));
  else if (year == 0)
    return g_strdup ("◯");
  else
    return g_strdup_printf (_("%d AD"), year);
}

static void
parse_hex_rgba (const gchar *hex, GdkRGBA *rgba, gfloat alpha)
{
  if (hex != NULL && gdk_rgba_parse (rgba, hex))
    {
      rgba->alpha = alpha;
      return;
    }
  rgba->red   = 0.25f;
  rgba->green = 0.52f;
  rgba->blue  = 0.85f;
  rgba->alpha = alpha;
}

static gint
calculate_ruler_step (gdouble pixels_per_year)
{
  const gint steps[] = { 1, 2, 5, 10, 25, 50, 100, 200, 250, 500, 1000 };
  for (gsize i = 0; i < G_N_ELEMENTS (steps); i++)
    {
      if (steps[i] * pixels_per_year >= 85.0)
        return steps[i];
    }
  return 1000;
}

/* =========================================================================
 * Camada 1: Períodos Históricos (Faixas de Fundo)
 * ========================================================================= */
static void
draw_periods_layer (BibleTimelineWidget *self,
                    GtkSnapshot         *snapshot,
                    gdouble              width,
                    gdouble              height)
{
  gdouble visible_start;
  gdouble visible_end;
  PangoContext *pango_ctx;
  gdouble label_end_x[6];

  if (self->periods == NULL || self->periods->len == 0)
    return;

  visible_start = x_to_year (self, 0, width);
  visible_end   = x_to_year (self, width, width);

  for (gint l = 0; l < 6; l++)
    label_end_x[l] = -1e9;

  pango_ctx = gtk_widget_get_pango_context (GTK_WIDGET (self));

  for (guint i = 0; i < self->periods->len; i++)
    {
      Period *period = g_ptr_array_index (self->periods, i);
      gint start_y = bible_period_get_start_year (period);
      gint end_y   = bible_period_get_end_year (period);

      gdouble x1, x2, box_w;
      GdkRGBA bg_color;
      graphene_rect_t rect;
      GdkRGBA border_color;
      graphene_rect_t left_line;
      const gchar *name;

      if (end_y < visible_start || start_y > visible_end)
        continue;

      x1 = MAX (0.0, year_to_x (self, start_y, width));
      x2 = MIN (width, year_to_x (self, end_y, width));
      box_w = x2 - x1;

      if (box_w < 1.0)
        continue;

      parse_hex_rgba (bible_period_get_corhex (period), &bg_color, 0.14f);

      rect = GRAPHENE_RECT_INIT ((float) x1,
                                 (float) RULER_HEIGHT,
                                 (float) box_w,
                                 (float) (height - RULER_HEIGHT));
      gtk_snapshot_append_color (snapshot, &bg_color, &rect);

      border_color = bg_color;
      border_color.alpha = 0.45f;
      left_line = GRAPHENE_RECT_INIT ((float) x1,
                                      (float) RULER_HEIGHT,
                                      1.0f,
                                      (float) (height - RULER_HEIGHT));
      gtk_snapshot_append_color (snapshot, &border_color, &left_line);

      name = bible_period_get_name (period);
      if (name != NULL && box_w > 50.0)
        {
          PangoLayout *layout = pango_layout_new (pango_ctx);
          GdkRGBA text_color;
          int text_w = 0, text_h = 0;
          gdouble drawn_text_w;
          gint chosen_lane = -1;
          gdouble label_y;

          pango_layout_set_text (layout, name, -1);
          pango_layout_set_width (layout, (int) ((box_w - 12.0) * PANGO_SCALE));
          pango_layout_set_ellipsize (layout, PANGO_ELLIPSIZE_END);

          pango_layout_get_pixel_size (layout, &text_w, &text_h);
          drawn_text_w = MIN ((gdouble) text_w, box_w - 12.0);

          /* Encontra a primeira linha livre no topo para o título não sobrepor outro */
          for (gint l = 0; l < 6; l++)
            {
              if (x1 + 6.0 >= label_end_x[l] + 12.0)
                {
                  chosen_lane = l;
                  break;
                }
            }

          if (chosen_lane >= 0)
            {
              label_end_x[chosen_lane] = x1 + 6.0 + drawn_text_w;
              label_y = RULER_HEIGHT + 6.0 + (chosen_lane * (text_h + 4.0));

              parse_hex_rgba (bible_period_get_corhex (period), &text_color, 0.85f);

              gtk_snapshot_save (snapshot);
              gtk_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT ((float) (x1 + 6.0),
                                                                      (float) label_y));
              gtk_snapshot_append_layout (snapshot, layout, &text_color);
              gtk_snapshot_restore (snapshot);
            }

          g_object_unref (layout);
        }
    }
}

/* =========================================================================
 * Camada 2: Atuações / Personagens (Barras com Alocação Dinâmica de Trilhas)
 * ========================================================================= */
static void
draw_functions_layer (BibleTimelineWidget *self,
                      GtkSnapshot         *snapshot,
                      gdouble              width,
                      gdouble              height)
{
  gdouble visible_start, visible_end;
  gdouble lane_end_x[MAX_LANES];

  gdouble base_y;

  PangoContext *pango_ctx;
  if (self->functions == NULL || self->functions->len == 0)
    return;

  visible_start = x_to_year (self, 0, width);
  visible_end   = x_to_year (self, width, width);

  /* Controla o pixel X final ocupado em cada trilha horizontal para evitar sobreposição */
  for (gint l = 0; l < MAX_LANES; l++)
    lane_end_x[l] = -1e9;

  base_y = RULER_HEIGHT + 30.0;
  pango_ctx = gtk_widget_get_pango_context (GTK_WIDGET (self));

  for (guint i = 0; i < self->functions->len; i++)
    {
      PersonFunction *func = g_ptr_array_index (self->functions, i);
      gint start_y = bible_person_function_get_start_year (func);
      gint end_y   = bible_person_function_get_end_year (func);

      gdouble x1, x2, bar_w;

      gint chosen_lane;

      gdouble y;

      GdkRGBA bar_color;
      graphene_rect_t bounds;
      GskRoundedRect rrect;

      HitBox hit;

      const gchar *label_text;
      if (end_y == 0)
        end_y = start_y + 1;

      if (end_y < visible_start || start_y > visible_end)
        continue;

      x1 = year_to_x (self, start_y, width);
      x2 = year_to_x (self, end_y, width);
      bar_w = MAX (22.0, x2 - x1);

      /* Encontra a primeira trilha livre */
      chosen_lane = -1;
      for (gint l = 0; l < MAX_LANES; l++)
        {
          if (x1 >= lane_end_x[l] + 8.0)
            {
              chosen_lane = l;
              break;
            }
        }

      if (chosen_lane < 0)
        continue;

      y = base_y + chosen_lane * (LANE_HEIGHT + LANE_SPACING);
      if (y + LANE_HEIGHT > height * 0.55)
        continue; /* Reserva a metade inferior da tela para os eventos */

      lane_end_x[chosen_lane] = x1 + bar_w;

      parse_hex_rgba (bible_person_function_get_corhex (func), &bar_color, 0.85f);

      bounds = GRAPHENE_RECT_INIT ((float) x1, (float) y,
                                   (float) bar_w, (float) (LANE_HEIGHT - 4.0));

      /* Desenha barra arredondada */
      gsk_rounded_rect_init_from_rect (&rrect, &bounds, 6.0f);
      gtk_snapshot_push_rounded_clip (snapshot, &rrect);
      gtk_snapshot_append_color (snapshot, &bar_color, &bounds);
      gtk_snapshot_pop (snapshot);

      /* Registra caixa de colisão para clique */
      hit.type   = HIT_ITEM_FUNCTION;
      hit.bounds = bounds;
      hit.model  = func;
      g_array_append_val (self->hit_boxes, hit);

      /* Texto (Título ou Nome da Função) */
      label_text = bible_person_function_get_title (func);
      if (label_text == NULL || label_text[0] == '\0')
        label_text = bible_person_function_get_name (func);

      if (label_text != NULL && bar_w > 28.0)
        {
          PangoLayout *layout = pango_layout_new (pango_ctx);

          GdkRGBA white = { 1.0f, 1.0f, 1.0f, 0.98f };

          pango_layout_set_text (layout, label_text, -1);
          pango_layout_set_width (layout, (int) ((bar_w - 12.0) * PANGO_SCALE));
          pango_layout_set_ellipsize (layout, PANGO_ELLIPSIZE_END);

          gtk_snapshot_save (snapshot);
          gtk_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT ((float) (x1 + 6.0),
                                                                  (float) (y + 6.0)));
          gtk_snapshot_append_layout (snapshot, layout, &white);
          gtk_snapshot_restore (snapshot);

          g_object_unref (layout);
        }
    }
}

/* =========================================================================
 * Camada 3: Eventos Históricos e Bíblicos (Marcadores + Trilhas na Base)
 * ========================================================================= */
static void
draw_events_layer (BibleTimelineWidget *self,
                   GtkSnapshot         *snapshot,
                   gdouble              width,
                   gdouble              height)
{
  gdouble visible_start, visible_end;
  guint max_visible_priority;

  gdouble lane_end_x[MAX_LANES];
  gdouble events_start_y;
  PangoContext *pango_ctx;
  if (self->events == NULL || self->events->len == 0)
    return;

  visible_start = x_to_year (self, 0, width);
  visible_end   = x_to_year (self, width, width);

  /* Calcula prioridade máxima visível conforme o zoom atual */
  max_visible_priority = 1;
  if (self->pixels_per_year >= 0.4)
    max_visible_priority = 2;
  if (self->pixels_per_year >= 1.2)
    max_visible_priority = 3;
  if (self->pixels_per_year >= 4.0)
    max_visible_priority = 5;

  for (gint l = 0; l < MAX_LANES; l++)
    lane_end_x[l] = -1e9;

  events_start_y = MAX (RULER_HEIGHT + 160.0, height * 0.56);
  pango_ctx = gtk_widget_get_pango_context (GTK_WIDGET (self));

  for (guint i = 0; i < self->events->len; i++)
    {
      Event *ev = g_ptr_array_index (self->events, i);
      gint start_y, end_y;
      gboolean has_duration;

      gdouble x1;
      const gchar *title;
      PangoLayout *layout;
      int text_w_pango = 0, text_h_pango = 0;
      gdouble card_w;
      gint chosen_lane;
      gdouble y;

      GdkRGBA accent_color;
      GdkRGBA stem_color;
      graphene_rect_t stem;
      GdkRGBA card_bg;
      graphene_rect_t bounds;
      GskRoundedRect rrect;
      graphene_rect_t pill;

      HitBox hit;

      GdkRGBA text_color;
      if (bible_event_get_priority (ev) > max_visible_priority)
        continue;

      start_y = bible_event_get_start_year (ev);
      end_y   = bible_event_get_end_year (ev);
      has_duration = (end_y != 0 && end_y > start_y);

      if ((has_duration ? end_y : start_y) < visible_start || start_y > visible_end)
        continue;

      x1 = year_to_x (self, start_y, width);
      title = bible_event_get_title (ev);

      layout = pango_layout_new (pango_ctx);
      pango_layout_set_text (layout, title ? title : _("Event"), -1);

      pango_layout_get_pixel_size (layout, &text_w_pango, &text_h_pango);

      //card_w = has_duration
      //         ? MAX ((gdouble) text_w_pango + 20.0, year_to_x (self, end_y, width) - x1)
      //         : (gdouble) text_w_pango + 20.0;
      //card_w = MIN (card_w, 260.0);
      if (has_duration) {
        gdouble duration_w = year_to_x (self, end_y, width) - x1;
        card_w = MAX ((gdouble) text_w_pango + 20.0, duration_w);
      } else {
        card_w = MIN ((gdouble) text_w_pango + 20.0, 260.0);
      }

      pango_layout_set_width (layout, (int) ((card_w - 16.0) * PANGO_SCALE));
      pango_layout_set_ellipsize (layout, PANGO_ELLIPSIZE_END);

      /* Aloca trilha sem colisão */
      chosen_lane = -1;
      for (gint l = 0; l < MAX_LANES; l++)
        {
          if (x1 >= lane_end_x[l] + 10.0)
            {
              chosen_lane = l;
              break;
            }
        }

      if (chosen_lane < 0)
        {
          g_object_unref (layout);
          continue;
        }

      y = events_start_y + chosen_lane * (LANE_HEIGHT + LANE_SPACING);
      if (y + LANE_HEIGHT > height - 8.0)
        {
          g_object_unref (layout);
          continue;
        }

      lane_end_x[chosen_lane] = x1 + card_w;

      parse_hex_rgba (bible_event_get_corhex (ev), &accent_color, 1.0f);

      /* Linha vertical pontual conectando a régua superior até o card do evento */
      stem_color = accent_color;
      stem_color.alpha = 0.35f;
      stem = GRAPHENE_RECT_INIT ((float) x1, (float) RULER_HEIGHT,
                                 1.5f, (float) (y - RULER_HEIGHT));
      gtk_snapshot_append_color (snapshot, &stem_color, &stem);

      /* Fundo do Card do Evento */
      card_bg = accent_color;
      card_bg.alpha = 0.18f;

      bounds = GRAPHENE_RECT_INIT ((float) x1, (float) y,
                                  (float) card_w, (float) (LANE_HEIGHT - 4.0));

      gsk_rounded_rect_init_from_rect (&rrect, &bounds, 5.0f);
      gtk_snapshot_push_rounded_clip (snapshot, &rrect);
      gtk_snapshot_append_color (snapshot, &card_bg, &bounds);

      /* Faixa lateral de destaque (3px) no card */
      pill = GRAPHENE_RECT_INIT ((float) x1, (float) y,
                                 3.5f, (float) (LANE_HEIGHT - 4.0));
      gtk_snapshot_append_color (snapshot, &accent_color, &pill);
      gtk_snapshot_pop (snapshot);

      /* Registra HitBox para clique */
      hit.type = HIT_ITEM_EVENT;
      hit.bounds = bounds;
      hit.model = ev;
      g_array_append_val (self->hit_boxes, hit);

      /* Pode ser que seja necessario o texto acompanhar o retangulo...
       gdouble text_x = MAX (0.0, x1) + 9.0;
gdouble visible_card_w = (x1 + card_w) - MAX (0.0, x1);

if (visible_card_w > 24.0)
  {
    pango_layout_set_width (layout, (int) ((visible_card_w - 16.0) * PANGO_SCALE));
    gtk_snapshot_save (snapshot);
    gtk_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT ((float) text_x,
                                                            (float) (y + 6.0)));
    gtk_snapshot_append_layout (snapshot, layout, &text_color);
    gtk_snapshot_restore (snapshot);
  }
       */

      /* Renderiza título do evento */
      gtk_widget_get_color (GTK_WIDGET (self), &text_color);

      gtk_snapshot_save (snapshot);
      gtk_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT ((float) (x1 + 9.0),
                                                              (float) (y + 6.0)));
      gtk_snapshot_append_layout (snapshot, layout, &text_color);
      gtk_snapshot_restore (snapshot);

      g_object_unref (layout);
    }
}

/* =========================================================================
 * Camada 4: Régua Cronológica Superior (Ticks e Rótulos BC/AD)
 * ========================================================================= */
static void
draw_ruler_layer (BibleTimelineWidget *self,
                  GtkSnapshot         *snapshot,
                  gdouble              width,
                  gdouble              height)
{
  gdouble visible_start, visible_end;
  gint step, first_tick;
  PangoContext *pango_ctx;
  GdkRGBA text_color;

  GdkRGBA ruler_bg = { 0.12f, 0.12f, 0.14f, 0.08f };
  GdkRGBA line_color = { 0.5f, 0.5f, 0.55f, 0.35f };
  graphene_rect_t bottom_border;
  graphene_rect_t ruler_rect = GRAPHENE_RECT_INIT (0, 0, (float) width, (float) RULER_HEIGHT);
  gtk_snapshot_append_color (snapshot, &ruler_bg, &ruler_rect);

  bottom_border = GRAPHENE_RECT_INIT (0, (float) (RULER_HEIGHT - 1.0),
                                         (float) width, 1.0f);
  gtk_snapshot_append_color (snapshot, &line_color, &bottom_border);

  visible_start = x_to_year (self, 0, width);
  visible_end   = x_to_year (self, width, width);
  step = calculate_ruler_step (self->pixels_per_year);

  first_tick = ((gint) floor (visible_start / step)) * step;

  pango_ctx = gtk_widget_get_pango_context (GTK_WIDGET (self));
  gtk_widget_get_color (GTK_WIDGET (self), &text_color);

  for (gint year = first_tick; year <= (gint) ceil (visible_end); year += step)
    {
      gchar *label_str;
      PangoLayout *layout;
      gdouble x = year_to_x (self, year, width);
      int text_w = 0, text_h = 0;

      GdkRGBA grid_color = { 0.5f, 0.5f, 0.55f, 0.10f };
      graphene_rect_t tick_line;
      graphene_rect_t grid_line = GRAPHENE_RECT_INIT ((float) x, (float) RULER_HEIGHT,
                                                      1.0f, (float) (height - RULER_HEIGHT));
      gtk_snapshot_append_color (snapshot, &grid_color, &grid_line);

      tick_line = GRAPHENE_RECT_INIT ((float) x, (float) (RULER_HEIGHT - 12.0),
                                                      1.5f, 12.0f);
      gtk_snapshot_append_color (snapshot, &line_color, &tick_line);

      label_str = format_year_label (year);
      layout = pango_layout_new (pango_ctx);
      pango_layout_set_text (layout, label_str, -1);

      pango_layout_get_pixel_size (layout, &text_w, &text_h);

      gtk_snapshot_save (snapshot);
      gtk_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT ((float) (x - (text_w / 2.0)),
                                                              (float) (RULER_HEIGHT - 16.0 - text_h)));
      gtk_snapshot_append_layout (snapshot, layout, &text_color);
      gtk_snapshot_restore (snapshot);

      g_object_unref (layout);
      g_free (label_str);
    }
}

/* =========================================================================
 * Método Principal de Desenho do Widget (GtkWidgetClass::snapshot)
 * ========================================================================= */
static void
bible_timeline_widget_snapshot (GtkWidget   *widget,
                                GtkSnapshot *snapshot)
{
  BibleTimelineWidget *self = BIBLE_TIMELINE_WIDGET (widget);
  gdouble width  = gtk_widget_get_width (widget);
  gdouble height = gtk_widget_get_height (widget);

  if (width <= 0 || height <= 0)
    return;

  /* Limpa as caixas de clique antes de redesenhar o quadro atual */
  g_array_set_size (self->hit_boxes, 0);

  draw_periods_layer   (self, snapshot, width, height);
  draw_functions_layer (self, snapshot, width, height);
  draw_events_layer    (self, snapshot, width, height);
  draw_ruler_layer     (self, snapshot, width, height);
}

/* =========================================================================
 * Popover de Detalhes e Detecção de Clique (GtkGestureClick)
 * ========================================================================= */
static void
show_item_popover (BibleTimelineWidget *self, const HitBox *hit)
{
  GdkRectangle rect = {
    .x      = (int) hit->bounds.origin.x,
    .y      = (int) hit->bounds.origin.y,
    .width  = (int) hit->bounds.size.width,
    .height = (int) hit->bounds.size.height
  };

  gtk_popover_set_pointing_to (GTK_POPOVER (self->popover), &rect);

  if (hit->type == HIT_ITEM_EVENT)
    {
      Event *ev = BIBLE_EVENT (hit->model);
      gchar *start_str = format_year_label (bible_event_get_start_year (ev));
      gint end_y = bible_event_get_end_year (ev);

      gchar *date_str = NULL;
      const gchar *desc;
      if (end_y != 0 && end_y != bible_event_get_start_year (ev))
        {
          gchar *end_str = format_year_label (end_y);
          date_str = g_strdup_printf ("%s – %s", start_str, end_str);
          g_free (end_str);
        }
      else
        {
          date_str = g_strdup (start_str);
        }

      gtk_label_set_text (GTK_LABEL (self->popover_title),
                          bible_event_get_title (ev) ? bible_event_get_title (ev) : _("Event"));
      gtk_label_set_text (GTK_LABEL (self->popover_subtitle), date_str);

      desc = bible_event_get_description (ev);
      gtk_label_set_text (GTK_LABEL (self->popover_body),
                          (desc && desc[0] != '\0') ? desc : _("No description available."));
      gtk_widget_set_visible (self->popover_body, TRUE);

      g_free (start_str);
      g_free (date_str);
    }
  else if (hit->type == HIT_ITEM_FUNCTION)
    {
      PersonFunction *func = BIBLE_PERSON_FUNCTION (hit->model);
      gchar *start_str = format_year_label (bible_person_function_get_start_year (func));
      gchar *end_str   = format_year_label (bible_person_function_get_end_year (func));

      const gchar *place = bible_person_function_get_place (func);
      gchar *sub = (place && place[0] != '\0')
                   ? g_strdup_printf ("%s • %s – %s", place, start_str, end_str)
                   : g_strdup_printf ("%s – %s", start_str, end_str);

      const gchar *title = bible_person_function_get_title (func);
      if (title == NULL || title[0] == '\0')
        title = bible_person_function_get_name (func);

      gtk_label_set_text (GTK_LABEL (self->popover_title), title ? title : "Role");
      gtk_label_set_text (GTK_LABEL (self->popover_subtitle), sub);
      gtk_label_set_text (GTK_LABEL (self->popover_body),
                          bible_person_function_get_name (func) ? bible_person_function_get_name (func) : "");

      g_free (start_str);
      g_free (end_str);
      g_free (sub);
    }

  gtk_popover_popup (GTK_POPOVER (self->popover));
}

static void
on_click_pressed (GtkGestureClick *gesture,
                  gint             n_press,
                  gdouble          x,
                  gdouble          y,
                  gpointer         user_data)
{
  BibleTimelineWidget *self = BIBLE_TIMELINE_WIDGET (user_data);
  graphene_point_t pt = GRAPHENE_POINT_INIT ((float) x, (float) y);

  /* Percorre de trás para frente para priorizar itens desenhados por cima */
  for (gint i = (gint) self->hit_boxes->len - 1; i >= 0; i--)
    {
      HitBox *hit = &g_array_index (self->hit_boxes, HitBox, i);
      if (graphene_rect_contains_point (&hit->bounds, &pt))
        {
          show_item_popover (self, hit);
          gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_CLAIMED);
          return;
        }
    }
}

/* =========================================================================
 * Controladores de Gestos: Arrasto (Pan) e Roda do Mouse (Zoom)
 * ========================================================================= */
static void
on_drag_begin (GtkGestureDrag *gesture,
               gdouble         start_x,
               gdouble         start_y,
               gpointer        user_data)
{
  BibleTimelineWidget *self = BIBLE_TIMELINE_WIDGET (user_data);
  self->drag_start_center_year = self->center_year;
}

static void
on_drag_update (GtkGestureDrag *gesture,
                gdouble         offset_x,
                gdouble         offset_y,
                gpointer        user_data)
{
  BibleTimelineWidget *self = BIBLE_TIMELINE_WIDGET (user_data);
  self->center_year = self->drag_start_center_year - (offset_x / self->pixels_per_year);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static gboolean
on_scroll (GtkEventControllerScroll *controller,
           gdouble                   dx,
           gdouble                   dy,
           gpointer                  user_data)
{
  BibleTimelineWidget *self = BIBLE_TIMELINE_WIDGET (user_data);

  if (dy != 0.0)
    {
      gdouble factor = (dy < 0) ? 1.2 : (1.0 / 1.2);
      gdouble new_zoom = CLAMP (self->pixels_per_year * factor, MIN_ZOOM, MAX_ZOOM);

      if (new_zoom != self->pixels_per_year)
        {
          self->pixels_per_year = new_zoom;
          gtk_widget_queue_draw (GTK_WIDGET (self));
        }
      return TRUE;
    }

  if (dx != 0.0)
    {
      self->center_year += (dx * 40.0) / self->pixels_per_year;
      gtk_widget_queue_draw (GTK_WIDGET (self));
      return TRUE;
    }

  return FALSE;
}

/* =========================================================================
 * Ciclo de Vida do Widget
 * ========================================================================= */
static void
bible_timeline_widget_size_allocate (GtkWidget *widget,
                                     int        width,
                                     int        height,
                                     int        baseline)
{
  BibleTimelineWidget *self = BIBLE_TIMELINE_WIDGET (widget);
  if (self->popover != NULL)
    gtk_popover_present (GTK_POPOVER (self->popover));
}

static void
bible_timeline_widget_dispose (GObject *object)
{
  BibleTimelineWidget *self = BIBLE_TIMELINE_WIDGET (object);

  g_clear_pointer (&self->popover, gtk_widget_unparent);
  g_clear_pointer (&self->periods, g_ptr_array_unref);
  g_clear_pointer (&self->events, g_ptr_array_unref);
  g_clear_pointer (&self->functions, g_ptr_array_unref);
  g_clear_pointer (&self->hit_boxes, g_array_unref);

  G_OBJECT_CLASS (bible_timeline_widget_parent_class)->dispose (object);
}

static void
bible_timeline_widget_class_init (BibleTimelineWidgetClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose        = bible_timeline_widget_dispose;
  widget_class->snapshot       = bible_timeline_widget_snapshot;
  widget_class->size_allocate  = bible_timeline_widget_size_allocate;

  gtk_widget_class_set_css_name (widget_class, "bible-timeline");
}

static void
bible_timeline_widget_init (BibleTimelineWidget *self)
{
  GtkWidget *box;
  GtkGesture *click;
  GtkGesture *drag;
  GtkEventController *scroll;

  self->center_year     = DEFAULT_YEAR;
  self->pixels_per_year = DEFAULT_ZOOM;
  self->hit_boxes       = g_array_new (FALSE, FALSE, sizeof (HitBox));

  gtk_widget_set_hexpand (GTK_WIDGET (self), TRUE);
  gtk_widget_set_vexpand (GTK_WIDGET (self), TRUE);
  gtk_widget_set_overflow (GTK_WIDGET (self), GTK_OVERFLOW_HIDDEN);

  /* Constrói o GtkPopover reutilizável para detalhes ao clicar */
  self->popover = gtk_popover_new ();
  gtk_widget_set_parent (self->popover, GTK_WIDGET (self));

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  gtk_widget_set_margin_top (box, 10);
  gtk_widget_set_margin_bottom (box, 10);
  gtk_widget_set_margin_start (box, 12);
  gtk_widget_set_margin_end (box, 12);

  self->popover_title = gtk_label_new (NULL);
  gtk_label_set_xalign (GTK_LABEL (self->popover_title), 0.0f);
  gtk_label_set_wrap (GTK_LABEL (self->popover_title), TRUE);
  gtk_label_set_max_width_chars (GTK_LABEL (self->popover_title), 36);
  gtk_widget_add_css_class (self->popover_title, "title-4");

  self->popover_subtitle = gtk_label_new (NULL);
  gtk_label_set_xalign (GTK_LABEL (self->popover_subtitle), 0.0f);
  gtk_widget_add_css_class (self->popover_subtitle, "caption");
  gtk_widget_add_css_class (self->popover_subtitle, "dim-label");

  self->popover_body = gtk_label_new (NULL);
  gtk_label_set_xalign (GTK_LABEL (self->popover_body), 0.0f);
  gtk_label_set_wrap (GTK_LABEL (self->popover_body), TRUE);
  gtk_label_set_max_width_chars (GTK_LABEL (self->popover_body), 40);

  gtk_box_append (GTK_BOX (box), self->popover_title);
  gtk_box_append (GTK_BOX (box), self->popover_subtitle);
  gtk_box_append (GTK_BOX (box), self->popover_body);
  gtk_popover_set_child (GTK_POPOVER (self->popover), box);

  /* Gesto de Clique (Hit-testing nos cards e barras) */
  click = gtk_gesture_click_new ();
  gtk_gesture_single_set_button (GTK_GESTURE_SINGLE (click), GDK_BUTTON_PRIMARY);
  g_signal_connect (click, "pressed", G_CALLBACK (on_click_pressed), self);
  gtk_widget_add_controller (GTK_WIDGET (self), GTK_EVENT_CONTROLLER (click));

  /* Gesto de Arrasto (Pan) */
  drag = gtk_gesture_drag_new ();
  g_signal_connect (drag, "drag-begin", G_CALLBACK (on_drag_begin), self);
  g_signal_connect (drag, "drag-update", G_CALLBACK (on_drag_update), self);
  gtk_widget_add_controller (GTK_WIDGET (self), GTK_EVENT_CONTROLLER (drag));

  /* Controlador de Scroll (Zoom) */
  scroll = gtk_event_controller_scroll_new (GTK_EVENT_CONTROLLER_SCROLL_BOTH_AXES |
                                            GTK_EVENT_CONTROLLER_SCROLL_DISCRETE);

  g_signal_connect (scroll, "scroll", G_CALLBACK (on_scroll), self);
  gtk_widget_add_controller (GTK_WIDGET (self), scroll);
}

/* =========================================================================
 * API Pública
 * ========================================================================= */
GtkWidget *
bible_timeline_widget_new (void)
{
  return g_object_new (BIBLE_TYPE_TIMELINE_WIDGET, NULL);
}

void
bible_timeline_widget_set_periods (BibleTimelineWidget *self, GPtrArray *periods)
{
  g_return_if_fail (BIBLE_IS_TIMELINE_WIDGET (self));
  g_clear_pointer (&self->periods, g_ptr_array_unref);
  if (periods != NULL)
    self->periods = g_ptr_array_ref (periods);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
bible_timeline_widget_set_events (BibleTimelineWidget *self, GPtrArray *events)
{
  g_return_if_fail (BIBLE_IS_TIMELINE_WIDGET (self));
  g_clear_pointer (&self->events, g_ptr_array_unref);
  if (events != NULL)
    self->events = g_ptr_array_ref (events);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
bible_timeline_widget_set_functions (BibleTimelineWidget *self, GPtrArray *functions)
{
  g_return_if_fail (BIBLE_IS_TIMELINE_WIDGET (self));
  g_clear_pointer (&self->functions, g_ptr_array_unref);
  if (functions != NULL)
    self->functions = g_ptr_array_ref (functions);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
bible_timeline_widget_zoom_in (BibleTimelineWidget *self)
{
  g_return_if_fail (BIBLE_IS_TIMELINE_WIDGET (self));
  self->pixels_per_year = CLAMP (self->pixels_per_year * 1.4, MIN_ZOOM, MAX_ZOOM);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
bible_timeline_widget_zoom_out (BibleTimelineWidget *self)
{
  g_return_if_fail (BIBLE_IS_TIMELINE_WIDGET (self));
  self->pixels_per_year = CLAMP (self->pixels_per_year / 1.4, MIN_ZOOM, MAX_ZOOM);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
bible_timeline_widget_reset_zoom (BibleTimelineWidget *self)
{
  g_return_if_fail (BIBLE_IS_TIMELINE_WIDGET (self));
  self->pixels_per_year = DEFAULT_ZOOM;
  self->center_year     = DEFAULT_YEAR;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
bible_timeline_widget_jump_to_year (BibleTimelineWidget *self, gint year)
{
  g_return_if_fail (BIBLE_IS_TIMELINE_WIDGET (self));
  self->center_year = (gdouble) year;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}
