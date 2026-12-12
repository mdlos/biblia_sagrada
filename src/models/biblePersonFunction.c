/* biblePersonFunction.c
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

#include "biblePersonFunction.h"

#include <libgorm.h>

struct _PersonFunction {
  GOrmModels parent_instance;

  guint id;
  guint person_id;
  gchar *name; // O papel exercido (ex: 'REI', 'PROFETA', 'JUIZ', 'SACERDOTE', 'GOVERNADOR'). Ótimo para filtros!
  gchar *title; // Detalhe do cargo para exibir na tela (ex: "Rei de Judá" de 1010 a 1003 A.C., e outro registro como "Rei de todo Israel" de 1003 a 970 A.C.).
  gchar *icon;
  gchar *place;// Facilita filtrar por localidade (ex: 'Judá', 'Israel', 'Babilônia', 'Egito').
  gint  start_year;
  gint  end_year;
  gchar *date_accuracy;
  gchar *corhex;

  gchar *locale;
};

G_DEFINE_FINAL_TYPE (PersonFunction, bible_person_function, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_PERSON_ID,
  PROP_NAME,
  PROP_TITLE,
  PROP_ICON,
  PROP_PLACE,
  PROP_START_YEAR,
  PROP_END_YEAR,
  PROP_DATE_ACCURACY,
  PROP_CORHEX,
  PROP_LOCALE,
  N_PROPS
};

static GParamSpec *obj_properties[N_PROPS] = { NULL, };

/* =========================================================================
 * Liberação de Memória (Finalize)
 * ========================================================================= */
static void
bible_person_function_finalize (GObject *object)
{
  PersonFunction *self = BIBLE_PERSON_FUNCTION (object);

  g_clear_pointer (&self->name, g_free);
  g_clear_pointer (&self->title, g_free);
  g_clear_pointer (&self->icon, g_free);
  g_clear_pointer (&self->place, g_free);
  g_clear_pointer (&self->date_accuracy, g_free);
  g_clear_pointer (&self->corhex, g_free);
  g_clear_pointer (&self->locale, g_free);

  G_OBJECT_CLASS (bible_person_function_parent_class)->finalize (object);
}

/* =========================================================================
 * GObject Property Getters & Setters
 * ========================================================================= */
static void
bible_person_function_set_property (GObject      *object,
                                    guint         property_id,
                                    const GValue *value,
                                    GParamSpec   *pspec)
{
  PersonFunction *self = BIBLE_PERSON_FUNCTION (object);

  switch (property_id)
    {
    case PROP_ID:
      bible_person_function_set_id (self, g_value_get_uint (value));
      break;
    case PROP_PERSON_ID:
      bible_person_function_set_person_id (self, g_value_get_uint (value));
      break;
    case PROP_NAME:
      bible_person_function_set_name (self, g_value_get_string (value));
      break;
    case PROP_TITLE:
      bible_person_function_set_title (self, g_value_get_string (value));
      break;
    case PROP_ICON:
      bible_person_function_set_icon (self, g_value_get_string (value));
      break;
    case PROP_PLACE:
      bible_person_function_set_place (self, g_value_get_string (value));
      break;
    case PROP_START_YEAR:
      bible_person_function_set_start_year (self, g_value_get_int (value));
      break;
    case PROP_END_YEAR:
      bible_person_function_set_end_year (self, g_value_get_int (value));
      break;
    case PROP_DATE_ACCURACY:
      bible_person_function_set_date_accuracy (self, g_value_get_string (value));
      break;
    case PROP_CORHEX:
      bible_person_function_set_corhex (self, g_value_get_string (value));
      break;
    case PROP_LOCALE:
      bible_person_function_set_locale (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_person_function_get_property (GObject    *object,
                                    guint       property_id,
                                    GValue     *value,
                                    GParamSpec *pspec)
{
  PersonFunction *self = BIBLE_PERSON_FUNCTION (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_PERSON_ID:
      g_value_set_uint (value, self->person_id);
      break;
    case PROP_NAME:
      g_value_set_string (value, self->name);
      break;
    case PROP_TITLE:
      g_value_set_string (value, self->title);
      break;
    case PROP_ICON:
      g_value_set_string (value, self->icon);
      break;
    case PROP_PLACE:
      g_value_set_string (value, self->place);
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
    case PROP_CORHEX:
      g_value_set_string (value, self->corhex);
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
bible_person_function_class_init (PersonFunctionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize     = bible_person_function_finalize;
  object_class->set_property = bible_person_function_set_property;
  object_class->get_property = bible_person_function_get_property;

  g_orm_models_class_set_table_name (models_class, "biblePersonFunction");

  obj_properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Primary key",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_PERSON_ID] =
    g_param_spec_uint ("person-id", "Person ID", "Foreign key to person",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_NAME] =
    g_param_spec_string ("name", "Name", "Role or function name",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_TITLE] =
    g_param_spec_string ("title", "Title", "Specific title for this role",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_ICON] =
    g_param_spec_string ("icon", "Icon", "Icon name or path",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_PLACE] =
    g_param_spec_string ("place", "Place", "Region or kingdom",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_START_YEAR] =
    g_param_spec_int ("start-year", "Start Year", "Start year of role (negative for BC)",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_END_YEAR] =
    g_param_spec_int ("end-year", "End Year", "End year of role (negative for BC)",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_DATE_ACCURACY] =
    g_param_spec_string ("date-accuracy", "Date Accuracy", "Accuracy of the dates",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_CORHEX] =
    g_param_spec_string ("corhex", "Color Hex", "Hexadecimal color code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Language/Locale code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPS, obj_properties);
}

static void
bible_person_function_init (PersonFunction *self)
{
  self->id = 0;
  self->person_id = 0;
  self->start_year = 0;
  self->end_year = 0;
}

PersonFunction *
bible_person_function_new (void)
{
  return g_object_new (BIBLE_TYPE_PERSON_FUNCTION, NULL);
}

/* =========================================================================
 * Getters Públicos
 * ========================================================================= */
guint
bible_person_function_get_id (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), 0);
  return self->id;
}

guint
bible_person_function_get_person_id (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), 0);
  return self->person_id;
}

const gchar *
bible_person_function_get_name (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), NULL);
  return self->name;
}

const gchar *
bible_person_function_get_title (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), NULL);
  return self->title;
}

const gchar *
bible_person_function_get_icon (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), NULL);
  return self->icon;
}

const gchar *
bible_person_function_get_place (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), NULL);
  return self->place;
}

gint
bible_person_function_get_start_year (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), 0);
  return self->start_year;
}

gint
bible_person_function_get_end_year (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), 0);
  return self->end_year;
}

const gchar *
bible_person_function_get_date_accuracy (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), NULL);
  return self->date_accuracy;
}

const gchar *
bible_person_function_get_corhex (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), NULL);
  return self->corhex;
}

const gchar *
bible_person_function_get_locale (PersonFunction *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON_FUNCTION (self), NULL);
  return self->locale;
}

/* =========================================================================
 * Setters Públicos
 * ========================================================================= */
void
bible_person_function_set_id (PersonFunction *self, guint id)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (self->id != id)
  {
    self->id = id;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ID]);
  }
}
void
bible_person_function_set_person_id (PersonFunction *self, guint person_id)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (self->person_id != person_id)
  {
    self->person_id = person_id;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_PERSON_ID]);
  }
}
void
bible_person_function_set_name (PersonFunction *self, const gchar *name)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (g_set_str (&self->name, name))
  g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_NAME]);
}
void
bible_person_function_set_title (PersonFunction *self, const gchar *title)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (g_set_str (&self->title, title))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_TITLE]);
}
void
bible_person_function_set_icon (PersonFunction *self, const gchar *icon)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (g_set_str (&self->icon, icon))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ICON]);
}
void
bible_person_function_set_place (PersonFunction *self, const gchar *place)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (g_set_str (&self->place, place))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_PLACE]);
}
void
bible_person_function_set_start_year (PersonFunction *self, gint start_year)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (self->start_year != start_year)
  {
    self->start_year = start_year;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_START_YEAR]);
  }
}
void
bible_person_function_set_end_year (PersonFunction *self, gint end_year)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (self->end_year != end_year)
  {
    self->end_year = end_year;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_END_YEAR]);
  }
}
void
bible_person_function_set_date_accuracy (PersonFunction *self, const gchar *date_accuracy)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (g_set_str (&self->date_accuracy, date_accuracy))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_DATE_ACCURACY]);
}
void
bible_person_function_set_corhex (PersonFunction *self, const gchar *corhex)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (g_set_str (&self->corhex, corhex))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_CORHEX]);
}
void
bible_person_function_set_locale (PersonFunction *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_PERSON_FUNCTION (self));
  if (g_set_str (&self->locale, locale))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_LOCALE]);
}
