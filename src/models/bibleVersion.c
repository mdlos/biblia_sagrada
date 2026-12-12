/* bibleVersion.c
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

#include <glib.h>
#include <libgorm.h>

#include "bibleVersion.h"

struct _Version {
  GOrmModels parent_instance;

  guint id;
  gchar *locale;
  gchar *version; /* Version Name */
  gchar *code;    /* Version Code */
};

enum {
  PROP_0,
  PROP_ID,
  PROP_LOCALE,
  PROP_VERSION,
  PROP_CODE,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

// Macro exata solicitada para herança na libgorm
G_DEFINE_FINAL_TYPE (Version, bible_version, G_ORM_TYPE_MODELS)

static void
bible_version_init (Version *self)
{
  self->id = 0;
  self->locale = NULL;
  self->version = NULL;
  self->code = NULL;
}

static void
bible_version_finalize (GObject *object)
{
  Version *self = BIBLE_VERSION (object);

  // Liberação segura de memória para evitar leaks
  g_free (self->locale);
  g_free (self->version);
  g_free (self->code);

  G_OBJECT_CLASS (bible_version_parent_class)->finalize (object);
}

static void
bible_version_get_property (GObject    *object,
                            guint       property_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  Version *self = BIBLE_VERSION (object);

  switch (property_id) {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_LOCALE:
      g_value_set_string (value, self->locale);
      break;
    case PROP_VERSION:
      g_value_set_string (value, self->version);
      break;
    case PROP_CODE:
      g_value_set_string (value, self->code);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
  }
}

static void
bible_version_set_property (GObject      *object,
                            guint         property_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  Version *self = BIBLE_VERSION (object);

  switch (property_id) {
    case PROP_ID:
      bible_version_set_id (self, g_value_get_uint (value));
      break;
    case PROP_LOCALE:
      bible_version_set_locale (self, g_value_get_string (value));
      break;
    case PROP_VERSION:
      bible_version_set_version (self, g_value_get_string (value));
      break;
    case PROP_CODE:
      bible_version_set_code (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
  }
}

static void
bible_version_class_init (VersionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize     = bible_version_finalize;
  object_class->get_property = bible_version_get_property;
  object_class->set_property = bible_version_set_property;

  g_orm_models_class_set_table_name (models_class, "bibleVersion");

  // 1. Campo id
  properties[PROP_ID] = g_param_spec_uint (
      "id", "ID", "ID único da versão",
      0, G_MAXUINT, 0,
      G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  // 2. Campo locale
  properties[PROP_LOCALE] = g_param_spec_string (
      "locale", "Locale", "Idioma/Região da versão",
      NULL,
      G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  // 3. Campo version_id (Sincronizado com o banco de dados)
  properties[PROP_VERSION] = g_param_spec_string (
      "version", "Version", "Nome descritivo da versão",
      NULL,
      G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  // 4. Campo code
  properties[PROP_CODE] = g_param_spec_string (
      "code", "Code", "Código identificador da versão",
      NULL,
      G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

Version *
bible_version_new (void)
{
  return g_object_new (BIBLE_TYPE_VERSION, NULL);
}

Version *
bible_version_new_by_code (const gchar *v_code, GOrmContext *context, GError **error)
{
  GPtrArray *existing_versions;
  Version *db_version = NULL;
  g_autoptr(GOrmQuery) v_query = g_orm_query_new ();
  GValue v_code_val = G_VALUE_INIT;

  g_value_init (&v_code_val, G_TYPE_STRING);
  g_value_set_string (&v_code_val, v_code);
  v_query = g_orm_query_filter (v_query, "code", "=", &v_code_val, NULL);
  g_orm_query_set_limit (v_query, 1);

  existing_versions = g_orm_models_filter (BIBLE_TYPE_VERSION, v_query, error, context);
  g_value_unset (&v_code_val);

  if (existing_versions && existing_versions->len > 0) {
    db_version = g_object_ref(BIBLE_VERSION (g_ptr_array_index (existing_versions, 0)));
  }
  g_ptr_array_unref (existing_versions);
  return db_version;
}

Version*
bible_version_new_ramdom (const gchar *locale, GOrmContext *context, GError **error){
  GValue locale_value = G_VALUE_INIT;
  GOrmQuery *query = g_orm_query_new ();
  GPtrArray *version;
  g_orm_query_set_limit (query, 1);
  g_orm_query_set_order_by (query, "RANDOM()");


  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string(&locale_value, locale);
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);

  version = g_orm_models_filter (BIBLE_TYPE_VERSION, query, error, context);

  if (version->len < 1){
    gchar **lt = g_strsplit(locale, "_", 2);
    g_object_unref (query);
    query = g_orm_query_new ();
    if (g_strv_length (lt)<=1){
      return NULL;
    }

    g_orm_query_set_limit (query, 1);
    g_orm_query_set_order_by (query, "RANDOM()");

    g_value_set_string(&locale_value, g_strdup(lt[0]));
    query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);
    version = g_orm_models_filter (BIBLE_TYPE_VERSION, query, error, context);

    g_value_unset(&locale_value);
    g_object_unref (query);

    if (version->len < 1)
      return NULL;
    return BIBLE_VERSION (g_ptr_array_index (version, 0));
  }

  g_value_unset(&locale_value);
  return BIBLE_VERSION (g_ptr_array_index (version, 0));
}

guint
bible_version_get_id (Version *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSION (self), 0);
  return self->id;
}

void
bible_version_set_id (Version *self, guint id)
{
  g_return_if_fail (BIBLE_IS_VERSION (self));
  if (self->id != id) {
    self->id = id;
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
  }
}

const gchar *
bible_version_get_locale (Version *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSION (self), NULL);
  return self->locale;
}

void
bible_version_set_locale (Version *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_VERSION (self));
  if (g_strcmp0 (self->locale, locale) != 0) {
    g_free (self->locale);
    self->locale = g_strdup (locale);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOCALE]);
  }
}

const gchar *
bible_version_get_version (Version *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSION (self), NULL);
  return self->version;
}

void
bible_version_set_version (Version *self, const gchar *version)
{
  g_return_if_fail (BIBLE_IS_VERSION (self));
  if (g_strcmp0 (self->version, version) != 0) {
    g_free (self->version);
    self->version = g_strdup (version);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VERSION]);
  }
}

const gchar *
bible_version_get_code (Version *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSION (self), NULL);
  return self->code;
}

void
bible_version_set_code (Version *self, const gchar *code)
{
  g_return_if_fail (BIBLE_IS_VERSION (self));
  if (g_strcmp0 (self->code, code) != 0) {
    g_free (self->code);
    self->code = g_strdup (code);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CODE]);
  }
}
