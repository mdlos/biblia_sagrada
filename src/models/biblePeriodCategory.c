/* biblePeriodCategory.c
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

#include "biblePeriodCategory.h"

#include <libgorm.h>

struct _PeriodCategory {
  GOrmModels parent_instance;

  guint id;
  gchar *name; // Eras Bíblicas e Impérios Mundiais, etc

  gchar *locale;
};

G_DEFINE_FINAL_TYPE (PeriodCategory, bible_period_category, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_NAME,
  PROP_LOCALE,
  N_PROPS
};

static GParamSpec *obj_properties[N_PROPS] = { NULL, };

/* =========================================================================
 * Liberação de Memória (Finalize)
 * ========================================================================= */
static void
bible_period_category_finalize (GObject *object)
{
  PeriodCategory *self = BIBLE_PERIOD_CATEGORY (object);

  g_clear_pointer (&self->name, g_free);
  g_clear_pointer (&self->locale, g_free);

  G_OBJECT_CLASS (bible_period_category_parent_class)->finalize (object);
}

/* =========================================================================
 * GObject Property Getters & Setters
 * ========================================================================= */
static void
bible_period_category_set_property (GObject      *object,
                                   guint         property_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)
{
  PeriodCategory *self = BIBLE_PERIOD_CATEGORY (object);

  switch (property_id)
    {
    case PROP_ID:
      bible_period_category_set_id (self, g_value_get_uint (value));
      break;
    case PROP_NAME:
      bible_period_category_set_name (self, g_value_get_string (value));
      break;
    case PROP_LOCALE:
      bible_period_category_set_locale (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_period_category_get_property (GObject    *object,
                                   guint       property_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  PeriodCategory *self = BIBLE_PERIOD_CATEGORY (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_NAME:
      g_value_set_string (value, self->name);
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
bible_period_category_class_init (PeriodCategoryClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize     = bible_period_category_finalize;
  object_class->set_property = bible_period_category_set_property;
  object_class->get_property = bible_period_category_get_property;

  g_orm_models_class_set_table_name (models_class, "biblePeriodCategory");

  obj_properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Primary key",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_NAME] =
    g_param_spec_string ("name", "Name", "Category name",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);
  obj_properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Locale",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPS, obj_properties);
}

static void
bible_period_category_init (PeriodCategory *self)
{
  self->id = 0;
}

PeriodCategory *
bible_period_category_new (void)
{
  return g_object_new (BIBLE_TYPE_PERIOD_CATEGORY, NULL);
}

/* =========================================================================
 * Getters Públicos
 * ========================================================================= */
guint
bible_period_category_get_id (PeriodCategory *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD_CATEGORY (self), 0);
  return self->id;
}

const gchar *
bible_period_category_get_name (PeriodCategory *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD_CATEGORY (self), NULL);
  return self->name;
}

const gchar *
bible_period_category_get_locale (PeriodCategory *self)
{
  g_return_val_if_fail (BIBLE_IS_PERIOD_CATEGORY (self), NULL);
  return self->locale;
}

/* =========================================================================
 * Setters Públicos
 * ========================================================================= */
void
bible_period_category_set_id (PeriodCategory *self, guint id)
{
  g_return_if_fail (BIBLE_IS_PERIOD_CATEGORY (self));
  if (self->id != id)
    {
      self->id = id;
      g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ID]);
    }
}

void
bible_period_category_set_name (PeriodCategory *self, const gchar *name)
{
  g_return_if_fail (BIBLE_IS_PERIOD_CATEGORY (self));
  if (g_set_str (&self->name, name))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_NAME]);
}

void
bible_period_category_set_locale (PeriodCategory *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_PERIOD_CATEGORY (self));
  if (g_set_str (&self->locale, locale))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_LOCALE]);
}

GPtrArray*
bible_period_category_search_locale (gchar *locale, GOrmContext *ctx, GError **error)
{
  g_autoptr(GOrmQuery) query = g_orm_query_new ();
  GPtrArray *res;

  GValue locale_value  = G_VALUE_INIT;

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string(&locale_value, locale);
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);

  res = g_orm_models_filter (BIBLE_TYPE_PERIOD_CATEGORY, query, error, ctx);

  g_value_unset(&locale_value);

  if (error && *error!=NULL){
    return NULL;
  }

  return res;
}
