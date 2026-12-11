/* quiz-card.h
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
#include <glib/gi18n.h>

#include "models/quizMedal.h"
#include "models/quizQuestion.h"
#include "models/quizOption.h"

#include <libgorm.h>

G_BEGIN_DECLS

#define QUIZ_TYPE_CARD (quiz_card_get_type())

G_DECLARE_FINAL_TYPE (QuizCard, quiz_card, QUIZ, CARD, AdwBin)

void      quiz_card_register (GTypeModule *module);

QuizCard  *quiz_card_new (Question *question, GtkWindow *parent);

void      quiz_card_set_question (QuizCard* card, Question *question);
void      quiz_card_set_medal (QuizCard* card, Medal *medal);

G_END_DECLS
