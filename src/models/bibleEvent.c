/* bibleEvent.c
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

#include "bibleEvent.h"

#include <libgorm.h>

struct _Event {
  GOrmModels parent_instance;

  guint id;
  gchar *title;// Evento Biblico - Exemplo Diluvio
  gchar *description;
  gint  start_year;
  guint start_month;
  guint start_day;
  gint  end_year;
  gchar *date_accuracy;
  guint category_id;// Biblico, Imperio etc.
  gchar *corhex;
  guint period_id;
  gchar *icon;
  guint priority;

  gchar *locale;
};

G_DEFINE_FINAL_TYPE (Event, bible_event, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_TITLE,
  PROP_DESCRIPTION,
  PROP_START_YEAR,
  PROP_START_MONTH,
  PROP_START_DAY,
  PROP_END_YEAR,
  PROP_DATE_ACCURACY,
  PROP_CATEGORY_ID,
  PROP_CORHEX,
  PROP_PERIOD_ID,
  PROP_ICON,
  PROP_PRIORITY,
  PROP_LOCALE,
  N_PROPS
};

static GParamSpec *obj_properties[N_PROPS] = { NULL, };

/* =========================================================================
 * Liberação de Memória (Finalize)
 * ========================================================================= */
static void
bible_event_finalize (GObject *object)
{
  Event *self = BIBLE_EVENT (object);

  g_clear_pointer (&self->title, g_free);
  g_clear_pointer (&self->description, g_free);
  g_clear_pointer (&self->date_accuracy, g_free);
  g_clear_pointer (&self->corhex, g_free);
  g_clear_pointer (&self->icon, g_free);
  g_clear_pointer (&self->locale, g_free);

  G_OBJECT_CLASS (bible_event_parent_class)->finalize (object);
}

/* =========================================================================
 * GObject Property Getters & Setters (Usados pelo ORM via g_object_get/set)
 * ========================================================================= */
static void
bible_event_set_property (GObject      *object,
                          guint         property_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  Event *self = BIBLE_EVENT (object);

  switch (property_id)
    {
    case PROP_ID:
      bible_event_set_id (self, g_value_get_uint (value));
      break;
    case PROP_TITLE:
      bible_event_set_title (self, g_value_get_string (value));
      break;
    case PROP_DESCRIPTION:
      bible_event_set_description (self, g_value_get_string (value));
      break;
    case PROP_START_YEAR:
      bible_event_set_start_year (self, g_value_get_int (value));
      break;
    case PROP_START_MONTH:
      bible_event_set_start_month (self, g_value_get_uint (value));
      break;
    case PROP_START_DAY:
      bible_event_set_start_day (self, g_value_get_uint (value));
      break;
    case PROP_END_YEAR:
      bible_event_set_end_year (self, g_value_get_int (value));
      break;
    case PROP_DATE_ACCURACY:
      bible_event_set_date_accuracy (self, g_value_get_string (value));
      break;
    case PROP_CATEGORY_ID:
      bible_event_set_category_id (self, g_value_get_uint (value));
      break;
    case PROP_CORHEX:
      bible_event_set_corhex (self, g_value_get_string (value));
      break;
    case PROP_PERIOD_ID:
      bible_event_set_period_id (self, g_value_get_uint (value));
      break;
    case PROP_ICON:
      bible_event_set_icon (self, g_value_get_string (value));
      break;
    case PROP_PRIORITY:
      bible_event_set_priority (self, g_value_get_uint (value));
      break;
    case PROP_LOCALE:
      bible_event_set_locale (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_event_get_property (GObject    *object,
                          guint       property_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
  Event *self = BIBLE_EVENT (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_TITLE:
      g_value_set_string (value, self->title);
      break;
    case PROP_DESCRIPTION:
      g_value_set_string (value, self->description);
      break;
    case PROP_START_YEAR:
      g_value_set_int (value, self->start_year);
      break;
    case PROP_START_MONTH:
      g_value_set_uint (value, self->start_month);
      break;
    case PROP_START_DAY:
      g_value_set_uint (value, self->start_day);
      break;
    case PROP_END_YEAR:
      g_value_set_int (value, self->end_year);
      break;
    case PROP_DATE_ACCURACY:
      g_value_set_string (value, self->date_accuracy);
      break;
    case PROP_CATEGORY_ID:
      g_value_set_uint (value, self->category_id);
      break;
    case PROP_CORHEX:
      g_value_set_string (value, self->corhex);
      break;
    case PROP_PERIOD_ID:
      g_value_set_uint (value, self->period_id);
      break;
    case PROP_ICON:
      g_value_set_string (value, self->icon);
      break;
    case PROP_PRIORITY:
      g_value_set_uint (value, self->priority);
      break;
    case PROP_LOCALE:
      g_value_set_string (value, self->locale);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* =========================================================================
 * Inicialização da Classe e Instância
 * ========================================================================= */
static void
bible_event_class_init (EventClass *klass)
{
  GObjectClass *object_class    = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  g_orm_models_class_set_table_name (models_class, "bibleEvent");

  object_class->finalize     = bible_event_finalize;
  object_class->set_property = bible_event_set_property;
  object_class->get_property = bible_event_get_property;

  obj_properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Primary key",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_TITLE] =
    g_param_spec_string ("title", "Title", "Event title",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_DESCRIPTION] =
    g_param_spec_string ("description", "Description", "Event details",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_START_YEAR] =
    g_param_spec_int ("start-year", "Start Year", "Start year (negative for BC)",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_START_MONTH] =
    g_param_spec_uint ("start-month", "Start Month", "Start month (1-12)",
                       0, 12, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_START_DAY] =
    g_param_spec_uint ("start-day", "Start Day", "Start day (1-31)",
                       0, 31, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_END_YEAR] =
    g_param_spec_int ("end-year", "End Year", "End year (negative for BC)",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_DATE_ACCURACY] =
    g_param_spec_string ("date-accuracy", "Date Accuracy", "Accuracy of the date",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_CATEGORY_ID] =
    g_param_spec_uint ("category-id", "Category ID", "Foreign key to category",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_CORHEX] =
    g_param_spec_string ("corhex", "Color Hex", "Hexadecimal color code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_PERIOD_ID] =
    g_param_spec_uint ("period-id", "Period ID", "Foreign key to period",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_ICON] =
    g_param_spec_string ("icon", "Icon", "Icon name or path",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_PRIORITY] =
    g_param_spec_uint ("priority", "Priority", "Zoom visibility priority",
                       0, G_MAXUINT, 1,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Language/Locale code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPS, obj_properties);
}

static void
bible_event_init (Event *self)
{
  self->id = 0;
  self->start_year = 0;
  self->start_month = 0;
  self->start_day = 0;
  self->end_year = 0;
  self->category_id = 0;
  self->period_id = 0;
  self->priority = 1;

  /*
   * Caso a libgorm defina o nome da tabela por instância (via propriedade ou método):
   * g_object_set (self, "table-name", "bibleEvent", NULL);
   * ou: g_orm_models_set_table_name (G_ORM_MODELS (self), "bibleEvent");
   */
}

Event *
bible_event_new (void)
{
  return g_object_new (BIBLE_TYPE_EVENT,
                       /* "table-name", "bibleEvent", */
                       NULL);
}

/* =========================================================================
 * Getters Públicos
 * ========================================================================= */
guint
bible_event_get_id (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), 0);
  return self->id;
}

const gchar *
bible_event_get_title (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), NULL);
  return self->title;
}

const gchar *
bible_event_get_description (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), NULL);
  return self->description;
}
gint
bible_event_get_start_year (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), 0);
  return self->start_year;
}
guint
bible_event_get_start_month (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), 0);
  return self->start_month;
}
guint
bible_event_get_start_day (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), 0);
  return self->start_day;
}
gint
bible_event_get_end_year (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), 0);
  return self->end_year;
}
const gchar *
bible_event_get_date_accuracy (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), NULL);
  return self->date_accuracy;
}
guint
bible_event_get_category_id (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), 0);
  return self->category_id;
}
const gchar *
bible_event_get_corhex (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), NULL);
  return self->corhex;
}
guint
bible_event_get_period_id (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), 0);
  return self->period_id;
}
const gchar *
bible_event_get_icon (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), NULL);
  return self->icon;
}
guint
bible_event_get_priority (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), 0);
  return self->priority;
}
const gchar *
bible_event_get_locale (Event *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT (self), NULL);
  return self->locale;
}
/* =========================================================================
• Setters Públicos (com g_object_notify_by_pspec)
• ========================================================================= */
void
bible_event_set_id (Event *self, guint id)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (self->id != id)
  {
    self->id = id;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ID]);
  }
}
void
bible_event_set_title (Event *self, const gchar *title)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (g_set_str (&self->title, title))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_TITLE]);
}
void
bible_event_set_description (Event *self, const gchar *description)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (g_set_str (&self->description, description))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_DESCRIPTION]);
}
void
bible_event_set_start_year (Event *self, gint start_year)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (self->start_year != start_year)
  {
    self->start_year = start_year;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_START_YEAR]);
  }
}
void
bible_event_set_start_month (Event *self, guint start_month)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (self->start_month != start_month)
  {
    self->start_month = start_month;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_START_MONTH]);
  }
}
void
bible_event_set_start_day (Event *self, guint start_day)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (self->start_day != start_day)
  {
    self->start_day = start_day;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_START_DAY]);
  }
}
void
bible_event_set_end_year (Event *self, gint end_year)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (self->end_year != end_year)
  {
    self->end_year = end_year;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_END_YEAR]);
  }
}
void
bible_event_set_date_accuracy (Event *self, const gchar *date_accuracy)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (g_set_str (&self->date_accuracy, date_accuracy))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_DATE_ACCURACY]);
}
void
bible_event_set_category_id (Event *self, guint category_id)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (self->category_id != category_id)
  {
    self->category_id = category_id;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_CATEGORY_ID]);
  }
}
void
bible_event_set_corhex (Event *self, const gchar *corhex)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (g_set_str (&self->corhex, corhex))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_CORHEX]);
}
void
bible_event_set_period_id (Event *self, guint period_id)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (self->period_id != period_id)
  {
    self->period_id = period_id;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_PERIOD_ID]);
  }
}
void
bible_event_set_icon (Event *self, const gchar *icon)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (g_set_str (&self->icon, icon))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ICON]);
}
void
bible_event_set_priority (Event *self, guint priority)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (self->priority != priority)
  {
    self->priority = priority;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_PRIORITY]);
  }
}
void
bible_event_set_locale (Event *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_EVENT (self));
  if (g_set_str (&self->locale, locale))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_LOCALE]);
}

GPtrArray*
bible_event_search_by_category_ids (GArray *category_ids, GOrmContext *ctx, GError **error)
{
  g_autoptr (GPtrArray) res = NULL;

  g_return_val_if_fail (category_ids != NULL, NULL);
  g_return_val_if_fail (ctx != NULL, NULL);

  res = g_ptr_array_new_with_free_func (g_object_unref);

  if (category_ids->len == 0)
    return g_steal_pointer (&res);

  for (guint i = 0; i < category_ids->len; i++) {
    guint cat_id = g_array_index (category_ids, guint, i);
    g_autoptr (GOrmQuery) query = g_orm_query_new ();
    GPtrArray *partial = NULL;

    GValue id_value  = G_VALUE_INIT;

    g_value_init(&id_value, G_TYPE_INT);
    g_value_set_int(&id_value, cat_id);

    query = g_orm_query_filter (query, "category_id", "=", &id_value, NULL);

    partial = g_orm_models_filter (BIBLE_TYPE_EVENT, query, error, ctx);

    g_value_unset(&id_value);

    if (error && *error != NULL)
      return NULL;

    if (partial != NULL) {
      for (guint j = 0; j < partial->len; j++) {
        Event *ev = g_ptr_array_index (partial, j);
        g_ptr_array_add (res, g_object_ref (ev));
      }
      g_ptr_array_unref (partial);
    }
  }

  return g_steal_pointer (&res);
}
