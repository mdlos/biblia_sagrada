/* biblePeriod.c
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

#include "biblePeriod.h"

#include <libgorm.h>

struct _Period {
  GOrmModels parent_instance;

  guint id;
  gchar *name; //Nome da era para exibir na faixa (ex: "Período dos Juízes", "Exílio na Babilônia").
  gchar *description;
  gint  start_year;
  gint  end_year;
  gchar *date_accuracy;
  guint category_id;
  gchar *corhex;
  guint parent_id;
  gchar *icon;

  gchar *locale;
};

G_DEFINE_FINAL_TYPE (Period, bible_period, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_NAME,
  PROP_DESCRIPTION,
  PROP_START_YEAR,
  PROP_END_YEAR,
  PROP_DATE_ACCURACY,
  PROP_CATEGORY_ID,
  PROP_CORHEX,
  PROP_PARENT_ID,
  PROP_ICON,
  PROP_LOCALE,
  N_PROPS
};

static GParamSpec *obj_properties[N_PROPS] = { NULL, };

/* =========================================================================
 * Liberação de Memória (Finalize)
 * ========================================================================= */
static void
bible_period_finalize (GObject *object)
{
  Period *self = BIBLE_PERIOD (object);

  g_clear_pointer (&self->name, g_free);
  g_clear_pointer (&self->description, g_free);
  g_clear_pointer (&self->date_accuracy, g_free);
  g_clear_pointer (&self->corhex, g_free);
  g_clear_pointer (&self->icon, g_free);
  g_clear_pointer (&self->locale, g_free);

  G_OBJECT_CLASS (bible_period_parent_class)->finalize (object);
}

/* =========================================================================
 * GObject Property Getters & Setters
 * ========================================================================= */
static void
bible_period_set_property (GObject      *object,
                           guint         property_id,
                           const GValue *value,
                           GParamSpec   *pspec)
{
  Period *self = BIBLE_PERIOD (object);

  switch (property_id)
    {
    case PROP_ID:
      bible_period_set_id (self, g_value_get_uint (value));
      break;
    case PROP_NAME:
      bible_period_set_name (self, g_value_get_string (value));
      break;
    case PROP_DESCRIPTION:
      bible_period_set_description (self, g_value_get_string (value));
      break;
    case PROP_START_YEAR:
      bible_period_set_start_year (self, g_value_get_int (value));
      break;
    case PROP_END_YEAR:
      bible_period_set_end_year (self, g_value_get_int (value));
      break;
    case PROP_DATE_ACCURACY:
      bible_period_set_date_accuracy (self, g_value_get_string (value));
      break;
    case PROP_CATEGORY_ID:
      bible_period_set_category_id (self, g_value_get_uint (value));
      break;
    case PROP_CORHEX:
      bible_period_set_corhex (self, g_value_get_string (value));
      break;
    case PROP_PARENT_ID:
      bible_period_set_parent_id (self, g_value_get_uint (value));
      break;
    case PROP_ICON:
      bible_period_set_icon (self, g_value_get_string (value));
      break;
    case PROP_LOCALE:
      bible_period_set_locale (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_period_get_property (GObject    *object,
                           guint       property_id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  Period *self = BIBLE_PERIOD (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_NAME:
      g_value_set_string (value, self->name);
      break;
    case PROP_DESCRIPTION:
      g_value_set_string (value, self->description);
      break;
    case PROP_START_YEAR:
      g_value_set_int (value, self->start_year);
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
    case PROP_PARENT_ID:
      g_value_set_uint (value, self->parent_id);
      break;
    case PROP_ICON:
      g_value_set_string (value, self->icon);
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
bible_period_class_init (PeriodClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize     = bible_period_finalize;
  object_class->set_property = bible_period_set_property;
  object_class->get_property = bible_period_get_property;

  g_orm_models_class_set_table_name (models_class, "biblePeriod");

  obj_properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Primary key",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_NAME] =
    g_param_spec_string ("name", "Name", "Period name",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_DESCRIPTION] =
    g_param_spec_string ("description", "Description", "Period description",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_START_YEAR] =
    g_param_spec_int ("start-year", "Start Year", "Start year (negative for BC)",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_END_YEAR] =
    g_param_spec_int ("end-year", "End Year", "End year (negative for BC)",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_DATE_ACCURACY] =
    g_param_spec_string ("date-accuracy", "Date Accuracy", "Accuracy of the dates",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_CATEGORY_ID] =
    g_param_spec_uint ("category-id", "Category ID", "Foreign key to period category",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_CORHEX] =
    g_param_spec_string ("corhex", "Color Hex", "Hexadecimal color code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_PARENT_ID] =
    g_param_spec_uint ("parent-id", "Parent ID", "Foreign key to parent period",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_ICON] =
    g_param_spec_string ("icon", "Icon", "Icon name or path",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Language/Locale code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPS, obj_properties);
}

static void
bible_period_init (Period *self)
{
  self->id = 0;
  self->start_year = 0;
  self->end_year = 0;
  self->category_id = 0;
  self->parent_id = 0;
}

Period *
bible_period_new (void)
{
  return g_object_new (BIBLE_TYPE_PERIOD, NULL);
}

/* =========================================================================
 * Getters Públicos
 * ========================================================================= */
guint
bible_period_get_id (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), 0);
  return self->id;
}

const gchar *
bible_period_get_name (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), NULL);
  return self->name;
}

const gchar *
bible_period_get_description (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), NULL);
  return self->description;
}

gint
bible_period_get_start_year (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), 0);
  return self->start_year;
}

gint
bible_period_get_end_year (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), 0);
  return self->end_year;
}

const gchar *
bible_period_get_date_accuracy (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), NULL);
  return self->date_accuracy;
}

guint
bible_period_get_category_id (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), 0);
  return self->category_id;
}

const gchar *
bible_period_get_corhex (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), NULL);
  return self->corhex;
}

guint
bible_period_get_parent_id (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), 0);
  return self->parent_id;
}

const gchar *
bible_period_get_icon (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), NULL);
  return self->icon;
}

const gchar *
bible_period_get_locale (Period *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD (self), NULL);
  return self->locale;
}

/* =========================================================================
 * Setters Públicos
 * ========================================================================= */
void
bible_period_set_id (Period *self, guint id)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (self->id != id)
    {
      self->id = id;
      g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ID]);
    }
}

void
bible_period_set_name (Period *self, const gchar *name)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (g_set_str (&self->name, name))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_NAME]);
}

void
bible_period_set_description (Period *self, const gchar *description)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (g_set_str (&self->description, description))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_DESCRIPTION]);
}
void
bible_period_set_start_year (Period *self, gint start_year)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (self->start_year != start_year)
  {
    self->start_year = start_year;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_START_YEAR]);
  }
}
void
bible_period_set_end_year (Period *self, gint end_year)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (self->end_year != end_year)
  {
    self->end_year = end_year;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_END_YEAR]);
  }
}
void
bible_period_set_date_accuracy (Period *self, const gchar *date_accuracy)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (g_set_str (&self->date_accuracy, date_accuracy))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_DATE_ACCURACY]);
}
void
bible_period_set_category_id (Period *self, guint category_id)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (self->category_id != category_id)
  {
    self->category_id = category_id;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_CATEGORY_ID]);
  }
}
void
bible_period_set_corhex (Period *self, const gchar *corhex)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (g_set_str (&self->corhex, corhex))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_CORHEX]);
}
void
bible_period_set_parent_id (Period *self, guint parent_id)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (self->parent_id != parent_id)
  {
    self->parent_id = parent_id;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_PARENT_ID]);
  }
}
void
bible_period_set_icon (Period *self, const gchar *icon)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (g_set_str (&self->icon, icon))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ICON]);
}
void
bible_period_set_locale (Period *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_PERIOD (self));
  if (g_set_str (&self->locale, locale))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_LOCALE]);
}

GPtrArray*
bible_period_search_by_category_ids (GArray *category_ids, GOrmContext *ctx, GError **error)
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

    partial = g_orm_models_filter (BIBLE_TYPE_PERIOD, query, error, ctx);

    g_value_unset(&id_value);

    if (error && *error != NULL)
      return NULL;

    if (partial != NULL) {
      for (guint j = 0; j < partial->len; j++) {
        Period *pr = g_ptr_array_index (partial, j);
        g_ptr_array_add (res, g_object_ref (pr));
      }
      g_ptr_array_unref (partial);
    }
  }

  return g_steal_pointer (&res);
}
