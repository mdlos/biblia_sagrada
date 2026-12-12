/* bibleMark.c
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

#include "config.h"

#include <libgorm.h>

#include "bibleMark.h"

struct _Mark {
  GOrmModels parent_instance;

  guint id;
  guint bNumber;
  guint cNumber;
  guint vNumber;
  gchar *color;
  gchar *author_uid;
};

G_DEFINE_FINAL_TYPE (Mark, bible_mark, G_ORM_TYPE_MODELS)

/* Identificadores das propriedades GObject */
enum {
  PROP_0,
  PROP_ID,
  PROP_BNUMBER,
  PROP_CNUMBER,
  PROP_VNUMBER,
  PROP_COLOR,
  PROP_AUTHOR_UID,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

/* Sobrescrita para leitura de propriedades do GObject */
static void
bible_mark_get_property (GObject    *object,
                         guint       property_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  Mark *self = BIBLE_MARK (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_BNUMBER:
      g_value_set_uint (value, self->bNumber);
      break;
    case PROP_CNUMBER:
      g_value_set_uint (value, self->cNumber);
      break;
    case PROP_VNUMBER:
      g_value_set_uint (value, self->vNumber);
      break;
    case PROP_COLOR:
      g_value_set_string (value, self->color);
      break;
    case PROP_AUTHOR_UID:
      g_value_set_string (value, self->author_uid);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* Sobrescrita para escrita de propriedades do GObject */
static void
bible_mark_set_property (GObject      *object,
                         guint         property_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  Mark *self = BIBLE_MARK (object);

  switch (property_id)
    {
    case PROP_ID:
      bible_mark_set_id (self, g_value_get_uint (value));
      break;
    case PROP_BNUMBER:
      bible_mark_set_bNumber (self, g_value_get_uint (value));
      break;
    case PROP_CNUMBER:
      bible_mark_set_cNumber (self, g_value_get_uint (value));
      break;
    case PROP_VNUMBER:
      bible_mark_set_vNumber (self, g_value_get_uint (value));
      break;
    case PROP_COLOR:
      bible_mark_set_color (self, g_value_get_string (value));
      break;
    case PROP_AUTHOR_UID:
      bible_mark_set_author_uid (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_mark_finalize (GObject *obj)
{
  Mark *self = BIBLE_MARK (obj);

  /* Libera a memória alocada dinamicamente para a string */
  g_free (self->author_uid);

  /* Encadeia a chamada para o destrutor da classe pai (Essencial no GObject) */
  G_OBJECT_CLASS (bible_mark_parent_class)->finalize (obj);
}

/* Inicialização da Classe */
static void
bible_mark_class_init (MarkClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  /* Configuração do Mapeamento ORM via funções nativas do libgorm */
  g_orm_models_class_set_primary_key (models_class, "id");
  g_orm_models_class_set_table_name (models_class, "bibleMark");

  /* Mapeia os métodos padrão de propriedades do GObject */
  object_class->get_property = bible_mark_get_property;
  object_class->set_property = bible_mark_set_property;

  /* Destrutor do GObject */
  object_class->finalize = bible_mark_finalize;

  /* Instanciação das GProperties exigidas pelo ORM do libgorm */
  properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Identificador único da marcação",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_BNUMBER] =
    g_param_spec_uint ("bNumber", "Book Number", "Número do Livro",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CNUMBER] =
    g_param_spec_uint ("cNumber", "Chapter Number", "Número do Capítulo",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_VNUMBER] =
    g_param_spec_uint ("vNumber", "Verse Number", "Número do Versículo",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_COLOR] =
    g_param_spec_string ("color", "Color Mark", "Color BookMark",
                         "#FFFF80",
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_AUTHOR_UID] =
    g_param_spec_string ("author_uid", "Author UID", "UUID do Autor",
                         "local",
                         G_PARAM_READWRITE | G_PARAM_STATIC_NICK | G_PARAM_STATIC_BLURB);

  /* Instala formalmente todas as propriedades criadas na classe */
  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

/* Inicialização da Instância */
static void
bible_mark_init (Mark *self)
{
  self->id = 0;
  self->bNumber = 0;
  self->cNumber = 0;
  self->vNumber = 0;
  self->author_uid = g_strdup ("local");
  self->color = g_strdup ("#FFFF80");
}

/* Construtor */
Mark *
bible_mark_new (void)
{
  return g_object_new (BIBLE_TYPE_MARK, NULL);
}

Mark*
bible_mark_new_with_search (guint bNumber, guint cNumber, guint vNumber, GOrmContext *context, GError **error)
{
  GPtrArray *res;
  g_autoptr (GOrmQuery) query = g_orm_query_new ();

  GValue bNumber_value = G_VALUE_INIT;
  GValue cNumber_value = G_VALUE_INIT;
  GValue vNumber_value = G_VALUE_INIT;

  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int(&bNumber_value, bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_value_init(&cNumber_value, G_TYPE_INT);
  g_value_set_int(&cNumber_value, cNumber);
  query = g_orm_query_filter (query, "cNumber","=", &cNumber_value, NULL);

  g_value_init(&vNumber_value, G_TYPE_INT);
  g_value_set_int(&vNumber_value, vNumber);
  query = g_orm_query_filter (query, "vNumber","=", &vNumber_value, NULL);

  res = g_orm_models_filter (BIBLE_TYPE_MARK, query, error, context);

  g_value_unset(&bNumber_value);
  g_value_unset(&cNumber_value);
  g_value_unset(&vNumber_value);
  if (error && *error){
    g_warning ("bible_mark_new_with_search: %s", ((GError*)*error)->message);
    return NULL;
  }

  if (res->len < 1)
    return NULL;

  return BIBLE_MARK(g_ptr_array_index (res, 0));
}

/* ========================================================================= */
/* GETTERS & SETTERS PÚBLICOS                                                */
/* ========================================================================= */

guint
bible_mark_get_id (Mark *self)
{
  g_return_val_if_fail (BIBLE_IS_MARK (self), 0);
  return self->id;
}

void
bible_mark_set_id (Mark *self, guint id)
{
  g_return_if_fail (BIBLE_IS_MARK (self));

  if (self->id != id) {
    self->id = id;
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
  }
}

guint
bible_mark_get_bNumber (Mark *self)
{
  g_return_val_if_fail (BIBLE_IS_MARK (self), 0);
  return self->bNumber;
}

void
bible_mark_set_bNumber (Mark *self, guint bNumber)
{
  g_return_if_fail (BIBLE_IS_MARK (self));

  if (self->bNumber != bNumber) {
    self->bNumber = bNumber;
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_BNUMBER]);
  }
}

guint
bible_mark_get_cNumber (Mark *self)
{
  g_return_val_if_fail (BIBLE_IS_MARK (self), 0);
  return self->cNumber;
}

void
bible_mark_set_cNumber (Mark *self, guint cNumber)
{
  g_return_if_fail (BIBLE_IS_MARK (self));

  if (self->cNumber != cNumber) {
    self->cNumber = cNumber;
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CNUMBER]);
  }
}

guint
bible_mark_get_vNumber (Mark *self)
{
  g_return_val_if_fail (BIBLE_IS_MARK (self), 0);
  return self->vNumber;
}

void
bible_mark_set_vNumber (Mark *self, guint vNumber)
{
  g_return_if_fail (BIBLE_IS_MARK (self));

  if (self->vNumber != vNumber) {
    self->vNumber = vNumber;
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VNUMBER]);
  }
}

const gchar *
bible_mark_get_author_uid (Mark *self)
{
  g_return_val_if_fail (BIBLE_IS_MARK (self), NULL);
  return self->author_uid;
}

void
bible_mark_set_author_uid (Mark *self, const gchar *author_uid)
{
  g_return_if_fail (BIBLE_IS_MARK (self));

  if (g_strcmp0 (self->author_uid, author_uid) != 0) {
    g_free (self->author_uid);
    self->author_uid = g_strdup (author_uid ? author_uid : "local");
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_AUTHOR_UID]);
  }
}

const gchar *
bible_mark_get_color (Mark *self)
{
  g_return_val_if_fail (BIBLE_IS_MARK (self), NULL);
  return self->color;
}

void
bible_mark_set_color (Mark *self, const gchar *color)
{
  g_return_if_fail (BIBLE_IS_MARK (self));

  if (g_strcmp0 (self->color, color) != 0) {
    g_free (self->color);
    self->color = g_strdup (color ? color : "#FFFF80");
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_COLOR]);
  }
}

GPtrArray *
bible_mark_get_marks (guint bNumber, guint cNumber, GOrmContext *context, GError **error)
{
  GPtrArray *res;
  g_autoptr (GOrmQuery) query = g_orm_query_new ();

  GValue bNumber_value = G_VALUE_INIT;
  GValue cNumber_value = G_VALUE_INIT;

  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int(&bNumber_value, bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_value_init(&cNumber_value, G_TYPE_INT);
  g_value_set_int(&cNumber_value, cNumber);
  query = g_orm_query_filter (query, "cNumber","=", &cNumber_value, NULL);

  res = g_orm_models_filter (BIBLE_TYPE_MARK, query, error, context);

  g_value_unset(&bNumber_value);
  g_value_unset(&cNumber_value);
  if (error && *error){
    g_warning ("bible_mark_get_marks: %s", ((GError*)*error)->message);
    return NULL;
  }
  return res;
}
