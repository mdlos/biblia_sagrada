/* bibleTag.c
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

#include <libgorm.h>

#include "bibleTag.h"

struct _Tag {
  GOrmModels parent_instance;

  guint id;
  gchar *text;     /* Text Tag */
  gchar *locale;   /* Locale Tag */
};

G_DEFINE_FINAL_TYPE (Tag, bible_tag, G_ORM_TYPE_MODELS)

/* IDs das Propriedades */
enum {
  PROP_0,
  PROP_ID,
  PROP_TEXT,
  PROP_LOCALE,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

/* --- Métodos do GObject (Set / Get Property) --- */

static void
bible_tag_set_property (GObject      *object,
                        guint         property_id,
                        const GValue *value,
                        GParamSpec   *pspec)
{
  Tag *self = BIBLE_TAG (object);

  switch (property_id) {
    case PROP_ID:
      bible_tag_set_id (self, g_value_get_uint (value));
      break;
    case PROP_TEXT:
      bible_tag_set_text (self, g_value_get_string (value));
      break;
    case PROP_LOCALE:
      bible_tag_set_locale (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
  }
}

static void
bible_tag_get_property (GObject    *object,
                        guint       property_id,
                        GValue     *value,
                        GParamSpec *pspec)
{
  Tag *self = BIBLE_TAG (object);

  switch (property_id) {
    case PROP_ID:
      g_value_set_uint (value, bible_tag_get_id (self));
      break;
    case PROP_TEXT:
      g_value_set_string (value, bible_tag_get_text (self));
      break;
    case PROP_LOCALE:
      g_value_set_string (value, bible_tag_get_locale (self));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
  }
}


static void
bible_tag_read (GOrmModels *self, GOrmContext *context)
{
  g_autofree gchar* sql = NULL;
  GError *error = NULL;

  GdaSqlParser *parser;
  GdaStatement *stmt;
  GdaSet *params = NULL;
  GdaDataModel *model;

  Tag *tag = BIBLE_TAG (self);

  if (BIBLE_TAG (self)->id){
    G_ORM_MODELS_CLASS (bible_tag_parent_class)->read (self, context);
    return;
  }

  sql = g_strdup_printf ("SELECT * FROM bibleTag WHERE text = ##text::string AND locale = ##locale::string");

  parser = gda_connection_create_parser (g_orm_context_get_conn (context));
  stmt = gda_sql_parser_parse_string (parser, sql, NULL, &error);
  g_object_unref (parser);

  if (error){
    g_message ("ERROR PARSING: %s", error->message);
    g_clear_error (&error);
    return;
  }

  gda_statement_get_parameters (stmt, &params, &error);
  if (error) {
    g_clear_error (&error);
  }

  if (params){
    GdaHolder *holder = gda_set_get_holder (params, "text");
    if (holder) {
      GValue gval = G_VALUE_INIT;
      g_value_init (&gval, G_TYPE_STRING);


      g_value_set_string (&gval, bible_tag_get_text (tag) );

      gda_holder_set_value (holder, &gval, &error);
      g_value_unset (&gval);
    }
    holder = gda_set_get_holder (params, "locale");
    if (holder) {
      GValue gval = G_VALUE_INIT;
      g_value_init (&gval, G_TYPE_STRING);


      g_value_set_string (&gval, bible_tag_get_locale (tag) );

      gda_holder_set_value (holder, &gval, &error);
      g_value_unset (&gval);
    }
  }

  model = gda_connection_statement_execute_select (g_orm_context_get_conn (context), stmt, params, &error);
  if (error){
    g_message ("ERROR SELECT READ: %s", error->message);
    g_clear_error (&error);
    if (params) g_object_unref (params);
    g_object_unref (stmt);
  }

  g_orm_models_populate_with_data (self, 0, model, &error);

  if (error) {
    g_message ("POPULATE: %s", error->message);
    g_clear_error (&error);
  }

  // Limpeza correta de recursos
  if (model) g_object_unref (model);
  if (params) g_object_unref (params);
  g_object_unref (stmt);
}

/* --- Dispose e Finalize --- */

static void
bible_tag_finalize (GObject *object)
{
  Tag *self = BIBLE_TAG (object);

  g_free (self->text);
  g_free (self->locale);

  G_OBJECT_CLASS (bible_tag_parent_class)->finalize (object);
}

/* --- Inicialização da Classe --- */

static void
bible_tag_class_init (TagClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *orm_class = G_ORM_MODELS_CLASS (klass);

  object_class->set_property = bible_tag_set_property;
  object_class->get_property = bible_tag_get_property;
  object_class->finalize = bible_tag_finalize;
  orm_class->read = bible_tag_read;

  /* Configuração do Nome da Tabela para a libgorm */
  g_orm_models_class_set_table_name (orm_class, "bibleTag");

  /* Definição das Propriedades */
  properties[PROP_ID] =
      g_param_spec_uint ("id",
                         "ID",
                         "Unique identifier for the Bible Tag",
                         0, G_MAXUINT, 0,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_TEXT] =
      g_param_spec_string ("text",
                           "Text",
                           "The tag text contents",
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_LOCALE] =
      g_param_spec_string ("locale",
                           "Locale",
                           "The regional locale for this tag",
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

/* --- Inicialização da Instância --- */

static void
bible_tag_init (Tag *self)
{
  self->id = 0;
  self->text = NULL;
  self->locale = NULL;
}

/**
 * bible_tag_new:
 *
 * Cria uma nova instância de #Tag.
 *
 * Returns: (transfer full): Uma nova #Tag, libere com g_object_unref()
 */
Tag *
bible_tag_new (void)
{
  return g_object_new (BIBLE_TYPE_TAG, NULL);
}

/**
 * bible_tag_new_with_data:
 * @text: O texto da tag
 * @locale: O idioma/localidade da tag
 *
 * Cria uma nova instância de #Tag já inicializada com dados.
 *
 * Returns: (transfer full): Uma nova #Tag
 */
Tag *
bible_tag_new_with_data (const gchar *text, const gchar *locale)
{
    return g_object_new (BIBLE_TYPE_TAG,
                         "text", text,
                         "locale", locale,
                         NULL);
}


/* --- Getters e Setters Públicos --- */

guint
bible_tag_get_id (Tag *self)
{
  g_return_val_if_fail (BIBLE_IS_TAG (self), 0);
  return self->id;
}

void
bible_tag_set_id (Tag *self, guint id)
{
  g_return_if_fail (BIBLE_IS_TAG (self));
  if (self->id != id) {
    self->id = id;
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
  }
}

const gchar *
bible_tag_get_text (Tag *self)
{
  g_return_val_if_fail (BIBLE_IS_TAG (self), NULL);
  return self->text;
}

void
bible_tag_set_text (Tag *self, const gchar *text)
{
  g_return_if_fail (BIBLE_IS_TAG (self));
  if (g_strcmp0 (self->text, text) != 0) {
    g_free (self->text);
    self->text = g_strdup (text);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TEXT]);
  }
}

const gchar *
bible_tag_get_locale (Tag *self)
{
  g_return_val_if_fail (BIBLE_IS_TAG (self), NULL);
  return self->locale;
}

void
bible_tag_set_locale (Tag *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_TAG (self));
  if (g_strcmp0 (self->locale, locale) != 0) {
    g_free (self->locale);
    self->locale = g_strdup (locale);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOCALE]);
  }
}

