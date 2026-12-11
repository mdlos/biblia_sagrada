/* bible-dialog-tags.h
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

#include <adwaita.h>
#include <libgorm.h>

#include "../models/biblePromises.h"

G_BEGIN_DECLS

/* Define o Tipo, a Macro e as funções de conversão para a nossa classe final */
#define BIBLE_TYPE_DIALOG_TAGS (bible_dialog_tags_get_type ())
G_DECLARE_FINAL_TYPE (BibleDialogTags, bible_dialog_tags, BIBLE, DIALOG_TAGS, AdwDialog)

/**
 * bible_dialog_tags_new:
 *
 * Cria e inicializa uma nova instância do diálogo BibleDialogTags.
 *
 * Returns: (transfer full): Um novo #GtkWidget do tipo #BibleDialogTags.
 */
BibleDialogTags *bible_dialog_tags_new (void);

void             bible_dialog_tags_set_promise (BibleDialogTags *self,
                                                Promises *promise);

G_END_DECLS
