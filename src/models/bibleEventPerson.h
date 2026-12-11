/* bibleEventPerson.h
 *
 * Copyright 2026 Teofanes Paz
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

#pragma once

#ifndef BIBLE_EVENT_PERSON_H
#define BIBLE_EVENT_PERSON_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_EVENT_PERSON (bible_event_person_get_type ())
G_DECLARE_FINAL_TYPE (EventPerson, bible_event_person, BIBLE, EVENT_PERSON, GOrmModels)

EventPerson *bible_event_person_new               (void);

/* Getters */
guint        bible_event_person_get_id            (EventPerson *self);
guint        bible_event_person_get_event_id      (EventPerson *self);
guint        bible_event_person_get_person_id     (EventPerson *self);
const gchar *bible_event_person_get_role_in_event (EventPerson *self);

/* Setters */
void         bible_event_person_set_id            (EventPerson *self, guint        id);
void         bible_event_person_set_event_id      (EventPerson *self, guint        event_id);
void         bible_event_person_set_person_id     (EventPerson *self, guint        person_id);
void         bible_event_person_set_role_in_event (EventPerson *self, const gchar *role_in_event);

G_END_DECLS

#endif /* BIBLE_EVENT_PERSON_H */
