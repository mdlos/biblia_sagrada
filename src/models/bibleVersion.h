/* bibleVersion.h
 *
 * Copyright 2026 Teofanes Paz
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

#ifndef __BIBLE_VERSION_H__
#define __BIBLE_VERSION_H__

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_VERSION (bible_version_get_type())

// Macro moderna para classes finais herdando de GOrmModels
G_DECLARE_FINAL_TYPE (Version, bible_version, BIBLE, VERSION, GOrmModels)

/* Construtor */
Version *bible_version_new (void);
Version *bible_version_new_by_code (const gchar *v_code, GOrmContext *context, GError **error);

Version*
bible_version_new_ramdom (const gchar *locale, GOrmContext *context, GError **error);

/* Getters e Setters */
guint        bible_version_get_id       (Version *self);
void         bible_version_set_id       (Version *self, guint id);

const gchar *bible_version_get_locale   (Version *self);
void         bible_version_set_locale   (Version *self, const gchar *locale);

const gchar *bible_version_get_version  (Version *self);
void         bible_version_set_version  (Version *self, const gchar *version);

const gchar *bible_version_get_code     (Version *self);
void         bible_version_set_code     (Version *self, const gchar *code);

G_END_DECLS

#endif /* __BIBLE_VERSION_H__ */
