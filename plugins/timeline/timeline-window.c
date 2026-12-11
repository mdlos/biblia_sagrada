#include "timeline-window.h"
#include "timeline-widget.h"

#include "models/bibleEvent.h"
#include "models/biblePeriod.h"
#include "models/biblePeriodCategory.h"
#include "models/bibleEventCategory.h"

#include "tools/tools_locale.h"

struct _BibleTimelineWindow {
  AdwWindow parent_instance;

  /* Split View & Container Principal */
  AdwOverlaySplitView *split_view;
  BibleTimelineWidget *timeline_widget;

  /* Controles da Barra Superior (HeaderBar) */
  GtkSearchEntry      *search_entry;
  GtkDropDown         *period_jump_dropdown;
  GtkToggleButton     *toggle_filters_btn;
  GtkButton           *zoom_out_btn;
  GtkButton           *zoom_reset_btn;
  GtkButton           *zoom_in_btn;

  /* Controles da Barra Lateral de Filtros */
  GtkButton           *reset_filters_btn;
  AdwPreferencesGroup *events_filter_group;
  AdwPreferencesGroup *periods_filter_group;
  AdwPreferencesGroup *figures_filter_group;

  AdwButtonRow        *get_more;

  GOrmContext         *context;
};

G_DEFINE_FINAL_TYPE (BibleTimelineWindow, bible_timeline_window, ADW_TYPE_WINDOW)


static void _populate_event_category     (BibleTimelineWindow *self);
static void _populate_period_category    (BibleTimelineWindow *self);
static void collect_switch_rows          (GtkWidget *widget, GList **list);
static void clear_preferences_group_rows (AdwPreferencesGroup *group);
static void reset_group_switches         (AdwPreferencesGroup *group);

static GArray *get_active_category_ids   (AdwPreferencesGroup *group);

static void on_get_more_clicked  (AdwButtonRow *button, BibleTimelineWindow *self);
/* =========================================================================
 * Callbacks da Barra Superior (Busca, Salto de Período e Zoom)
 * ========================================================================= */
static void
on_search_changed (GtkSearchEntry      *entry,
                   BibleTimelineWindow *self)
{
  const gchar *query = gtk_editable_get_text (GTK_EDITABLE (entry));
  g_debug ("Search query changed: %s", query);

  /* TODO: Repassar o termo de busca para o BibleTimelineWidget filtrar/destacar */
}

static void
on_period_jump_selected (GtkDropDown         *dropdown,
                         GParamSpec          *pspec,
                         BibleTimelineWindow *self)
{
  guint selected = gtk_drop_down_get_selected (dropdown);
  if (selected == GTK_INVALID_LIST_POSITION)
    return;

  g_debug ("Jump to period index: %u", selected);

  /* TODO: Buscar o período selecionado e animar o scroll da timeline para start_year */
}

static void
on_zoom_in_clicked (GtkButton           *button,
                    BibleTimelineWindow *self)
{
  g_debug ("Zoom In clicked");
  bible_timeline_widget_zoom_in (self->timeline_widget);
}

static void
on_zoom_out_clicked (GtkButton           *button,
                     BibleTimelineWindow *self)
{
  g_debug ("Zoom Out clicked");
  bible_timeline_widget_zoom_out (self->timeline_widget);
}

static void
on_zoom_reset_clicked (GtkButton           *button,
                       BibleTimelineWindow *self)
{
  g_debug ("Zoom Reset clicked");
  bible_timeline_widget_reset_zoom (self->timeline_widget);
}

/* =========================================================================
 * Callbacks dos Filtros (Sidebar)
 * ========================================================================= */
static void
on_filter_switch_changed (GObject             *object,
                          GParamSpec          *pspec,
                          BibleTimelineWindow *self)
{
  g_autoptr (GArray) period_ids = get_active_category_ids (self->periods_filter_group);
  g_autoptr (GArray) event_ids  = get_active_category_ids (self->events_filter_group);

  GError *error = NULL;

  g_autoptr (GPtrArray) events  = NULL;
  g_autoptr (GPtrArray) periods = NULL;

  g_message ("Períodos ativos: %u | Eventos ativos: %u", period_ids->len, event_ids->len);

  g_message ("Filters updated -> queue redraw on timeline");

  /* TODO: Atualizar estado de visibilidade no BibleTimelineWidget e chamar gtk_widget_queue_draw()

  GPtrArray *ar = g_ptr_array_new();
  Event *ev = bible_event_new ();
  bible_event_set_title (ev, "Cativeiro");
  bible_event_set_start_year (ev, -722);
  bible_event_set_end_year (ev, -430);

  g_ptr_array_add (ar, ev);
  bible_timeline_widget_set_events (self->timeline_widget, ar);

  GPtrArray *per = g_ptr_array_new();
  Period *pr = bible_period_new ();
  bible_period_set_name (pr, "Reinado Babilônico");
  bible_period_set_description (pr, "Babilônico");
  bible_period_set_start_year (pr, -650);
  bible_period_set_end_year (pr, -548);

  g_ptr_array_add (per, pr);
  bible_timeline_widget_set_periods (self->timeline_widget, per);

*/

  events = bible_event_search_by_category_ids (event_ids, self->context, &error);
  if (error != NULL) {
    g_warning ("Erro ao filtrar eventos: %s", error->message);
    g_clear_error (&error);
  } else {
    bible_timeline_widget_set_events (self->timeline_widget, events);
  }

  periods = bible_period_search_by_category_ids (period_ids, self->context, &error);
  if (error != NULL) {
    g_warning ("Erro ao filtrar períodos: %s", error->message);
    g_clear_error (&error);
  } else {
    bible_timeline_widget_set_periods (self->timeline_widget, periods);
  }

}

static void
on_reset_filters_clicked (GtkButton           *button,
                          BibleTimelineWindow *self)
{
  reset_group_switches (self->events_filter_group);
  reset_group_switches (self->periods_filter_group);
  // reset_group_switches (self->figures_filter_group);

}

/* =========================================================================
 * Inicialização da Classe e Instância
 * ========================================================================= */

/* Finalização / Liberação de Memória */
static void
bible_timeline_window_finalize (GObject *object)
{
  BibleTimelineWindow *self = BIBLE_TIMELINE_WINDOW (object);

  if (self->context)
    g_object_unref (self->context);

  G_OBJECT_CLASS (bible_timeline_window_parent_class)->finalize (object);
}

static void
bible_timeline_window_dispose (GObject *object)
{
  gtk_widget_dispose_template (GTK_WIDGET (object), BIBLE_TYPE_TIMELINE_WINDOW);

  G_OBJECT_CLASS (bible_timeline_window_parent_class)->dispose (object);
}

static void
bible_timeline_window_class_init (BibleTimelineWindowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = bible_timeline_window_dispose;
  object_class->finalize = bible_timeline_window_finalize;

  g_type_ensure (BIBLE_TYPE_TIMELINE_WIDGET);

  /* Ajuste o caminho do GResource conforme o prefixo definido no seu .gresource.xml */
  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/org/temple/Bible/plugins/timeline/timeline-window.ui");

  /* Bind dos widgets do XML */
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, split_view);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, timeline_widget);

  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, search_entry);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, period_jump_dropdown);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, toggle_filters_btn);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, zoom_out_btn);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, zoom_reset_btn);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, zoom_in_btn);

  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, reset_filters_btn);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, events_filter_group);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, periods_filter_group);
  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, figures_filter_group);

  gtk_widget_class_bind_template_child (widget_class, BibleTimelineWindow, get_more);

}

static void
bible_timeline_window_init (BibleTimelineWindow *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  /* Conexão dos sinais da barra superior */
  g_signal_connect (self->search_entry, "search-changed",
                    G_CALLBACK (on_search_changed), self);
  g_signal_connect (self->period_jump_dropdown, "notify::selected",
                    G_CALLBACK (on_period_jump_selected), self);
  g_signal_connect (self->zoom_in_btn, "clicked",
                    G_CALLBACK (on_zoom_in_clicked), self);
  g_signal_connect (self->zoom_out_btn, "clicked",
                    G_CALLBACK (on_zoom_out_clicked), self);
  g_signal_connect (self->zoom_reset_btn, "clicked",
                    G_CALLBACK (on_zoom_reset_clicked), self);

  /* Conexão do botão de reset de filtros */
  g_signal_connect (self->reset_filters_btn, "clicked",
                    G_CALLBACK (on_reset_filters_clicked), self);

  g_signal_connect (self->get_more, "activated",
                    G_CALLBACK (on_get_more_clicked), self);
}

BibleTimelineWindow *
bible_timeline_window_new (GtkWindow   *parent_window,
                           GOrmContext *context)
{
  BibleTimelineWindow *self;

  self = g_object_new (BIBLE_TYPE_TIMELINE_WINDOW,
                       "application", g_application_get_default (),
                       "transient-for", parent_window,
                       NULL);

  bible_timeline_window_set_context (self, context);

  return self;
}

void
bible_timeline_window_set_context (BibleTimelineWindow *self, GOrmContext *context)
{

  g_return_if_fail (BIBLE_IS_TIMELINE_WINDOW (self));
  g_return_if_fail (context != NULL);

  if (self->context)
    g_object_unref (self->context);

  self->context = g_object_ref (context);

  _populate_event_category (self);
  _populate_period_category (self);

  on_filter_switch_changed (NULL, NULL, self);
}

static void
add_category_switch_row (BibleTimelineWindow *self,
                         AdwPreferencesGroup *group,
                         guint                category_id,
                         const gchar         *title)
{
  AdwSwitchRow *row = ADW_SWITCH_ROW (adw_switch_row_new ());
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
  adw_switch_row_set_active (row, TRUE);

  g_object_set_data (G_OBJECT (row), "category-id", GUINT_TO_POINTER (category_id));
  g_signal_connect (row, "notify::active",
                    G_CALLBACK (on_filter_switch_changed), self);

  adw_preferences_group_add (group, GTK_WIDGET (row));
}

static void
_populate_event_category (BibleTimelineWindow *self)
{
  GPtrArray *res = NULL;
  GError *error = NULL;

  g_autofree gchar *locale = NULL;

  g_return_if_fail (self->context != NULL);

  clear_preferences_group_rows (self->events_filter_group);

  locale = tools_locale_get_default ();
  res = bible_event_category_search_locale (locale, self->context, &error);

  if (error != NULL) {
    g_warning ("Erro ao buscar categorias de evento (%s): %s", locale, error->message);
    g_clear_error (&error);
    return;
  }

  if (res == NULL)
    return;

  for (guint i = 0; i < res->len; i++){
    EventCategory *cat = BIBLE_EVENT_CATEGORY (g_ptr_array_index (res, i));
    guint pk = bible_event_category_get_id (cat);
    const gchar *name = bible_event_category_get_name (cat);

    add_category_switch_row (self, self->events_filter_group, pk, name);
  }

  g_ptr_array_unref (res);
}

static void
_populate_period_category (BibleTimelineWindow *self)
{
  GPtrArray *res = NULL;
  GError *error = NULL;

  g_autofree gchar *locale = NULL;

  g_return_if_fail (self->context != NULL);

  clear_preferences_group_rows (self->periods_filter_group);

  locale = tools_locale_get_default ();
  res = bible_period_category_search_locale (locale, self->context, &error);

  if (error != NULL){
    g_warning ("Erro ao buscar categorias de período (%s): %s", locale, error->message);
    g_clear_error (&error);
    return;
  }

  if (res == NULL)
    return;

  for (guint i = 0; i < res->len; i++){
    PeriodCategory *cat = BIBLE_PERIOD_CATEGORY (g_ptr_array_index (res, i));
    guint pk = bible_period_category_get_id (cat);
    const gchar *name = bible_period_category_get_name (cat);

    add_category_switch_row (self, self->periods_filter_group, pk, name);
  }

  g_ptr_array_unref (res);
}

static GArray *
get_active_category_ids (AdwPreferencesGroup *group)
{
  GArray *ids = g_array_new (FALSE, FALSE, sizeof (guint));
  g_autoptr (GList) rows = NULL;

  collect_switch_rows (GTK_WIDGET (group), &rows);

  for (GList *l = rows; l != NULL; l = l->next) {
    AdwSwitchRow *row = ADW_SWITCH_ROW (l->data);
    if (adw_switch_row_get_active (row)) {
      guint id = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (row), "category-id"));
      g_array_append_val (ids, id);
    }
  }

  return ids;
}

/* Percorre os filhos do grupo e coleta todos os AdwSwitchRow */
static void
collect_switch_rows (GtkWidget *widget, GList **list)
{
  for (GtkWidget *child = gtk_widget_get_first_child (widget);
       child != NULL;
       child = gtk_widget_get_next_sibling (child))
  {
    if (ADW_IS_SWITCH_ROW (child))
      *list = g_list_prepend (*list, child);
    else
      collect_switch_rows (child, list);
  }
}

static void
clear_preferences_group_rows (AdwPreferencesGroup *group)
{
  g_autoptr (GList) rows = NULL;
  collect_switch_rows (GTK_WIDGET (group), &rows);

  for (GList *l = rows; l != NULL; l = l->next)
    adw_preferences_group_remove (group, GTK_WIDGET (l->data));
}

static void
reset_group_switches (AdwPreferencesGroup *group)
{
  g_autoptr (GList) rows = NULL;
  collect_switch_rows (GTK_WIDGET (group), &rows);

  for (GList *l = rows; l != NULL; l = l->next)
    adw_switch_row_set_active (ADW_SWITCH_ROW (l->data), TRUE);
}

static void
on_get_more_clicked  (AdwButtonRow *button, BibleTimelineWindow *self)
{
  GtkUriLauncher *launcher = gtk_uri_launcher_new ("https://teofanesp12.gitlab.io/bible/plugins-datas/#timeline");
  gtk_uri_launcher_launch (launcher, GTK_WINDOW (self), NULL, NULL, NULL);
  g_object_unref (launcher);
}
