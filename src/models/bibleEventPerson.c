/* bibleEventPerson.c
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
#include "bibleEventPerson.h"
// Card de Detalhes (GtkPopover): Ao abrir os detalhes de um evento (ex: Queda de Jerusalém),
// podemos lista os personagens vinculados exibindo o nome (de biblePerson) junto com
// o papel específico naquele dia (de role_in_event, ex: "Rei de Judá capturado", "Profeta que advertiu").

struct _EventPerson {
  GOrmModels parent_instance;

  guint  id;
  guint  event_id;
  guint  person_id;
  gchar *role_in_event;
};

G_DEFINE_FINAL_TYPE (EventPerson, bible_event_person, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_EVENT_ID,
  PROP_PERSON_ID,
  PROP_ROLE_IN_EVENT,
  N_PROPS
};

static GParamSpec *obj_properties[N_PROPS] = { NULL, };

/* =========================================================================
 * Liberação de Memória (Finalize)
 * ========================================================================= */
static void
bible_event_person_finalize (GObject *object)
{
  EventPerson *self = BIBLE_EVENT_PERSON (object);

  g_clear_pointer (&self->role_in_event, g_free);

  G_OBJECT_CLASS (bible_event_person_parent_class)->finalize (object);
}

/* =========================================================================
 * GObject Property Getters & Setters
 * ========================================================================= */
static void
bible_event_person_set_property (GObject      *object,
                                 guint         property_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  EventPerson *self = BIBLE_EVENT_PERSON (object);

  switch (property_id)
    {
    case PROP_ID:
      bible_event_person_set_id (self, g_value_get_uint (value));
      break;
    case PROP_EVENT_ID:
      bible_event_person_set_event_id (self, g_value_get_uint (value));
      break;
    case PROP_PERSON_ID:
      bible_event_person_set_person_id (self, g_value_get_uint (value));
      break;
    case PROP_ROLE_IN_EVENT:
      bible_event_person_set_role_in_event (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_event_person_get_property (GObject    *object,
                                 guint       property_id,
                                 GValue     *value,
                                 GParamSpec *pspec)
{
  EventPerson *self = BIBLE_EVENT_PERSON (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_EVENT_ID:
      g_value_set_uint (value, self->event_id);
      break;
    case PROP_PERSON_ID:
      g_value_set_uint (value, self->person_id);
      break;
    case PROP_ROLE_IN_EVENT:
      g_value_set_string (value, self->role_in_event);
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
bible_event_person_class_init (EventPersonClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize     = bible_event_person_finalize;
  object_class->set_property = bible_event_person_set_property;
  object_class->get_property = bible_event_person_get_property;

  g_orm_models_class_set_table_name (models_class, "bibleEventPerson");

  obj_properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Primary key",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_EVENT_ID] =
    g_param_spec_uint ("event-id", "Event ID", "Foreign key to bibleEvent",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_PERSON_ID] =
    g_param_spec_uint ("person-id", "Person ID", "Foreign key to biblePerson",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  obj_properties[PROP_ROLE_IN_EVENT] =
    g_param_spec_string ("role-in-event", "Role in Event", "Specific participation in the event",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPS, obj_properties);
}

static void
bible_event_person_init (EventPerson *self)
{
  self->id = 0;
  self->event_id = 0;
  self->person_id = 0;
}

EventPerson *
bible_event_person_new (void)
{
  return g_object_new (BIBLE_TYPE_EVENT_PERSON, NULL);
}

/* =========================================================================
 * Getters Públicos
 * ========================================================================= */
guint
bible_event_person_get_id (EventPerson *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT_PERSON (self), 0);
  return self->id;
}

guint
bible_event_person_get_event_id (EventPerson *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT_PERSON (self), 0);
  return self->event_id;
}

guint
bible_event_person_get_person_id (EventPerson *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT_PERSON (self), 0);
  return self->person_id;
}

const gchar *
bible_event_person_get_role_in_event (EventPerson *self)
{
  g_return_val_if_fail (BIBLE_IS_EVENT_PERSON (self), NULL);
  return self->role_in_event;
}

/* =========================================================================
 * Setters Públicos
 * ========================================================================= */
void
bible_event_person_set_id (EventPerson *self, guint id)
{
  g_return_if_fail (BIBLE_IS_EVENT_PERSON (self));
  if (self->id != id)
    {
      self->id = id;
      g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ID]);
    }
}

void
bible_event_person_set_event_id (EventPerson *self, guint event_id)
{
  g_return_if_fail (BIBLE_IS_EVENT_PERSON (self));
  if (self->event_id != event_id)
    {
      self->event_id = event_id;
      g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_EVENT_ID]);
    }
}

void
bible_event_person_set_person_id (EventPerson *self, guint person_id)
{
  g_return_if_fail (BIBLE_IS_EVENT_PERSON (self));
  if (self->person_id != person_id)
    {
      self->person_id = person_id;
      g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_PERSON_ID]);
    }
}

void
bible_event_person_set_role_in_event (EventPerson *self, const gchar *role_in_event)
{
  g_return_if_fail (BIBLE_IS_EVENT_PERSON (self));
  if (g_set_str (&self->role_in_event, role_in_event))
    g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ROLE_IN_EVENT]);
}
