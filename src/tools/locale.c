/* locale.c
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

#include "tools_locale.h"
#include "tools_context.h"

#include <locale.h>
#include <libintl.h>

#include <gtk/gtk.h>

#include "../models/bibleVersion.h"

guint
tools_locale_get_version_default (void){
  g_autoptr(GSettings) settings = g_settings_new(APPLICATION_ID);
  return (guint)g_settings_get_int (settings, "locale-version");
}

guint
tools_locale_get_version_default_or_ramdom (void)
{
  guint version_id = tools_locale_get_version_default();

  if (version_id==0){
    g_autofree gchar *locale = tools_locale_get_default();
    GError *error=NULL;
    g_autoptr(Version) version = bible_version_new_ramdom (locale, tools_context_get_default(), &error);
    if (error!=NULL)
      return 0;
    return bible_version_get_id (version);
  }

  return version_id;
}

Version*
tools_locale_get_version_object (gboolean read){
  Version *version = NULL;
  guint version_id = tools_locale_get_version_default();

  if (version_id<=0){
    g_autofree gchar *locale = tools_locale_get_default();
    GError *error=NULL;
    version = bible_version_new_ramdom (locale, tools_context_get_default(), &error);
  }else{
    version = bible_version_new ();
    bible_version_set_id (version, version_id);

    if (read)
      g_orm_models_read (G_ORM_MODELS (version), tools_context_get_default());
  }

  return version;
}

gchar*
tools_get_locale_default (void){
  GSettings *settings = g_settings_new(APPLICATION_ID);
  gchar *locale = g_settings_get_string (settings, "locale");
  g_object_unref(settings);

  /* Quando for 'default' ele pega a informação do sistema... */
  if (g_strcmp0 (locale, "default")==0){
    const gchar * const *langs = g_get_language_names();
    g_free(locale);
    if (langs && langs[0]) {
      // Se o primeiro idioma for "C" (padrão quando não configurado), mudamos para "en"
      if (g_strcmp0(langs[0], "C") == 0) {
        return g_strdup("en.utf8");
      }
      return g_strdup(langs[0]);
    }

    return g_strdup("en.utf8");
  }

  return locale;
}

gchar*
tools_locale_get_default (void){
  g_autofree gchar *locale = tools_get_locale_default ();
  gchar **array_de_textos = g_strsplit(locale, ".", 2);

  if (g_strv_length(array_de_textos) >= 1){
    return g_strdup(array_de_textos[0]);
  }
  /*
  gchar *idioma_carregado;
  gchar **array_de_textos = g_strsplit(setlocale (LC_ALL, ""), ".", 2);

  if (g_strv_length(array_de_textos) >= 1){
    idioma_carregado = g_strdup(array_de_textos[0]);
  }else{
    idioma_carregado = g_strdup ("en");
  }

  if (g_strcmp0 (idioma_carregado, "C")==0){
    idioma_carregado = g_strdup ("en");
  }

  // g_print("%s\n", idioma_carregado);
  //const gchar * const *langs = g_get_language_names();
  //g_print("%s, %s\n", langs[0], langs[1]);

  //if (g_strcmp0 (idioma_carregado, "en_US")==0){
  //  idioma_carregado = g_strdup ("en");
  //}
  return g_strdup (idioma_carregado);
  */

  return g_strdup ("en");
}

gchar*
tools_locale_get_default_prefix (void)
{
  gchar *prefix_idioma;
  gchar **lt;

  lt = g_strsplit(tools_locale_get_default(), "_", 2);
  if (g_strv_length (lt)>=1){
    prefix_idioma = g_strdup(lt[0]);
  }else{
    prefix_idioma = g_strdup ("en");
  }

  g_strfreev(lt);
  //g_print ("PREFIX LANG: %s\n", prefix_idioma);
  return prefix_idioma;
}

gboolean
tools_locale_validade (const gchar *locale_text)
{
  // Define a Regex padrão POSIX/GLib (idioma minúsculo, país maiúsculo opcional, etc)
  // Aceita formatos como: pt, pt_BR, pt_BR.UTF-8, fr_FR@euro
  const gchar *pattern = "^[a-z]{2,3}(_[A-Z]{2,4})?(\\.[a-zA-Z0-9_-]+)?(@[a-zA-Z0-9_-]+)?$";
  GRegex *regex = g_regex_new (pattern, G_REGEX_OPTIMIZE, 0, NULL);

  gboolean is_valid = FALSE;

  if (locale_text != NULL && strlen (locale_text) > 0) {
    is_valid = g_regex_match (regex, locale_text, 0, NULL);
  }
  g_regex_unref (regex);

  return is_valid;
}
