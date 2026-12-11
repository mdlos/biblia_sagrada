/* bible-preferences.h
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

#pragma once

#include <adwaita.h>
#include <gtk/gtk.h>

G_BEGIN_DECLS

#define BIBLE_TYPE_PREFERENCES_DIALOG (bible_preferences_dialog_get_type ())

G_DECLARE_FINAL_TYPE (BiblePreferencesDialog, bible_preferences_dialog, BIBLE, PREFERENCES_DIALOG, AdwPreferencesDialog)

/**
 * bible_preferences_dialog_new:
 * @parent: A janela pai (GtkWindow) que chamou as preferências.
 *
 * Cria e inicializa uma nova instância do diálogo de preferências da Bíblia.
 *
 * Returns: Um ponteiro para o novo widget (GtkWidget) criado.
 */
AdwDialog *
bible_preferences_dialog_new (void);


void bible_preferences_dialog_focus_locale (BiblePreferencesDialog *preferences);

//AdwDialog *
//create_preferences_dialog (GtkWindow *parent, GSettings *settings);

G_END_DECLS
