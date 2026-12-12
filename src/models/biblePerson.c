/* biblePerson.c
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

#include "biblePerson.h"

#include <libgorm.h>

struct _Person {
  GOrmModels parent_instance;

  guint id;
  gchar *name;
  gchar *title;
  gchar *icon;
  gint  year_birth;
  gint  year_death;
  gchar *date_accuracy;
  gchar *group_title;
  gchar *biography;
  gchar *corhex;

  gchar *reference;

  gchar *locale;
};

G_DEFINE_FINAL_TYPE (Person, bible_person, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_NAME,
  PROP_TITLE,
  PROP_ICON,
  PROP_YEAR_BIRTH,
  PROP_YEAR_DEATH,
  PROP_DATE_ACCURACY,
  PROP_GROUP_TITLE,
  PROP_BIOGRAPHY,
  PROP_CORHEX,
  PROP_REFERENCE,
  PROP_LOCALE,
  N_PROPS
};

static GParamSpec *obj_properties[N_PROPS] = { NULL, };

/* =========================================================================
 * Liberação de Memória (Finalize)
 * ========================================================================= */
static void
bible_person_finalize (GObject *object)
{
  Person *self = BIBLE_PERSON (object);

  g_clear_pointer (&self->name, g_free);
  g_clear_pointer (&self->title, g_free);
  g_clear_pointer (&self->icon, g_free);
  g_clear_pointer (&self->date_accuracy, g_free);
  g_clear_pointer (&self->group_title, g_free);
  g_clear_pointer (&self->biography, g_free);
  g_clear_pointer (&self->corhex, g_free);
  g_clear_pointer (&self->reference, g_free);
  g_clear_pointer (&self->locale, g_free);

  G_OBJECT_CLASS (bible_person_parent_class)->finalize (object);
}

/* =========================================================================
 * GObject Property Getters & Setters
 * ========================================================================= */
static void
bible_person_set_property (GObject      *object,
                           guint         property_id,
                           const GValue *value,
                           GParamSpec   *pspec)
{
  Person *self = BIBLE_PERSON (object);

  switch (property_id)
    {
    case PROP_ID:
      bible_person_set_id (self, g_value_get_uint (value));
      break;
    case PROP_NAME:
      bible_person_set_name (self, g_value_get_string (value));
      break;
    case PROP_TITLE:
      bible_person_set_title (self, g_value_get_string (value));
      break;
    case PROP_ICON:
      bible_person_set_icon (self, g_value_get_string (value));
      break;
    case PROP_YEAR_BIRTH:
      bible_person_set_year_birth (self, g_value_get_int (value));
      break;
    case PROP_YEAR_DEATH:
      bible_person_set_year_death (self, g_value_get_int (value));
      break;
    case PROP_DATE_ACCURACY:
      bible_person_set_date_accuracy (self, g_value_get_string (value));
      break;
    case PROP_GROUP_TITLE:
      bible_person_set_group_title (self, g_value_get_string (value));
      break;
    case PROP_BIOGRAPHY:
      bible_person_set_biography (self, g_value_get_string (value));
      break;
    case PROP_CORHEX:
      bible_person_set_corhex (self, g_value_get_string (value));
      break;
    case PROP_REFERENCE:
      bible_person_set_reference (self, g_value_get_string (value));
      break;
    case PROP_LOCALE:
      bible_person_set_locale (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_person_get_property (GObject    *object,
                           guint       property_id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  Person *self = BIBLE_PERSON (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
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
    case PROP_YEAR_BIRTH:
      g_value_set_int (value, self->year_birth);
      break;
    case PROP_YEAR_DEATH:
      g_value_set_int (value, self->year_death);
      break;
    case PROP_DATE_ACCURACY:
      g_value_set_string (value, self->date_accuracy);
      break;
    case PROP_GROUP_TITLE:
      g_value_set_string (value, self->group_title);
      break;
    case PROP_BIOGRAPHY:
      g_value_set_string (value, self->biography);
      break;
    case PROP_CORHEX:
      g_value_set_string (value, self->corhex);
      break;
    case PROP_REFERENCE:
      g_value_set_string (value, self->reference);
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
bible_person_class_init (PersonClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize     = bible_person_finalize;
  object_class->set_property = bible_person_set_property;
  object_class->get_property = bible_person_get_property;

  g_orm_models_class_set_table_name (models_class, "biblePerson");

  obj_properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Primary key",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_NAME] =
    g_param_spec_string ("name", "Name", "Person name",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_TITLE] =
    g_param_spec_string ("title", "Title", "Person title",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_ICON] =
    g_param_spec_string ("icon", "Icon", "Icon name or path",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_YEAR_BIRTH] =
    g_param_spec_int ("year-birth", "Year of Birth", "Birth year (negative for BC)",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_YEAR_DEATH] =
    g_param_spec_int ("year-death", "Year of Death", "Death year (negative for BC)",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_DATE_ACCURACY] =
    g_param_spec_string ("date-accuracy", "Date Accuracy", "Accuracy of the dates",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_GROUP_TITLE] =
    g_param_spec_string ("group-title", "Group Title", "Kingdom or group title",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_BIOGRAPHY] =
    g_param_spec_string ("biography", "Biography", "Person biography",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_CORHEX] =
    g_param_spec_string ("corhex", "Color Hex", "Hexadecimal color code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_REFERENCE] =
    g_param_spec_string ("reference", "Reference", "Biblical reference",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Language/Locale code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPS, obj_properties);
}

static void
bible_person_init (Person *self)
{
  self->id = 0;
  self->year_birth = 0;
  self->year_death = 0;
}

Person *
bible_person_new (void)
{
  return g_object_new (BIBLE_TYPE_PERSON, NULL);
}

/* =========================================================================
 * Getters Públicos
 * ========================================================================= */
guint
bible_person_get_id (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), 0);
  return self->id;
}

const gchar *
bible_person_get_name (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->name;
}

const gchar *
bible_person_get_title (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->title;
}

const gchar *
bible_person_get_icon (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->icon;
}

gint
bible_person_get_year_birth (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), 0);
  return self->year_birth;
}

gint
bible_person_get_year_death (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), 0);
  return self->year_death;
}

const gchar *
bible_person_get_date_accuracy (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->date_accuracy;
}

const gchar *
bible_person_get_group_title (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->group_title;
}

const gchar *
bible_person_get_biography (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->biography;
}

const gchar *
bible_person_get_corhex (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->corhex;
}

const gchar *
bible_person_get_reference (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->reference;
}

const gchar *
bible_person_get_locale (Person *self)
{
  g_return_val_if_fail (BIBLE_IS_PERSON (self), NULL);
  return self->locale;
}

/* =========================================================================
 * Setters Públicos
 * ========================================================================= */
void
bible_person_set_id (Person *self, guint id)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (self->id != id)
  {
    self->id = id;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ID]);
  }
}
void
bible_person_set_name (Person *self, const gchar *name)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->name, name))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_NAME]);
}
void
bible_person_set_title (Person *self, const gchar *title)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->title, title))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_TITLE]);
}
void
bible_person_set_icon (Person *self, const gchar *icon)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->icon, icon))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ICON]);
}
void
bible_person_set_year_birth (Person *self, gint year_birth)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (self->year_birth != year_birth)
  {
    self->year_birth = year_birth;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_YEAR_BIRTH]);
  }
}
void
bible_person_set_year_death (Person *self, gint year_death)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (self->year_death != year_death)
  {
    self->year_death = year_death;
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_YEAR_DEATH]);
  }
}
void
bible_person_set_date_accuracy (Person *self, const gchar *date_accuracy)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->date_accuracy, date_accuracy))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_DATE_ACCURACY]);
}
void
bible_person_set_group_title (Person *self, const gchar *group_title)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->group_title, group_title))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_GROUP_TITLE]);
}
void
bible_person_set_biography (Person *self, const gchar *biography)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->biography, biography))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_BIOGRAPHY]);
}
void
bible_person_set_corhex (Person *self, const gchar *corhex)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->corhex, corhex))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_CORHEX]);
}
void
bible_person_set_reference (Person *self, const gchar *reference)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->reference, reference))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_REFERENCE]);
}
void
bible_person_set_locale (Person *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_PERSON (self));
  if (g_set_str (&self->locale, locale))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_LOCALE]);
}
