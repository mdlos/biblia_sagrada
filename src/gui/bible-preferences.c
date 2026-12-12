/* bible-preferences.c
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

#include <glib/gi18n.h>

#include <adwaita.h>
#include <gtk/gtk.h>

#include "bible-preferences.h"
#include "bible-window.h"
#include "../tools/database.h"
#include "../tools/tools_locale.h"
#include "bible-application.h"

#include "../tools/tools_context.h"
#include "../tools/tools_ie_zip.h"

#include "../models/bibleVersion.h"

#include "import_export/bible-import-export.h"

struct _BiblePreferencesDialog {
  AdwPreferencesDialog parent_instance;

  GtkScrolledWindow    *scrolled_themes;
  GtkToggleButton      *btn_theme_system;
  GtkToggleButton      *btn_theme_light;
  GtkToggleButton      *btn_theme_dark;

  AdwToggleGroup      *toggle_justification;
  GtkFontDialogButton *btn_font;
  AdwEntryRow         *row_font_family;
  AdwSpinRow          *row_font_size;

  AdwEntryRow         *row_locale;
  AdwComboRow         *combo_versions;

  AdwToggleGroup      *toggle_search_view;
  AdwSpinRow          *row_search_limit;

  GtkButton           *btn_apply_version;
  GtkButton           *btn_remove_version;
  GtkButton           *btn_import;
  GtkButton           *btn_export;

  GSettings           *settings;
};

// 1. Use G_DEFINE_TYPE em vez de G_DEFINE_FINAL_TYPE_WITH_PRIVATE
G_DEFINE_TYPE (BiblePreferencesDialog, bible_preferences_dialog, ADW_TYPE_PREFERENCES_DIALOG)

static void on_combo_row_selected (GObject *combo_row, GParamSpec *pspec, gpointer user_data);
static void select_combo_per_version (AdwComboRow *combo_row, guint version_alvo);

static gboolean
theme_button_mapping_get (GValue   *value,
                          GVariant *variant,
                          gpointer  user_data)
{
  const gchar *expected_theme = (const gchar *)user_data;
  const gchar *current_theme = g_variant_get_string (variant, NULL);

  // Define o estado do botão "active" baseado se a string condiz com a esperada
  g_value_set_boolean (value, g_strcmp0 (current_theme, expected_theme) == 0);
  return TRUE;
}

static GVariant *
theme_button_mapping_set (const GValue       *value,
                          const GVariantType *expected_type,
                          gpointer            user_data)
{
  const gchar *expected_theme = (const gchar *)user_data;
  gboolean is_active = g_value_get_boolean (value);

  // Se este botão foi clicado (passou a ser TRUE), retorna o nome do tema para salvar no GSettings
  if (is_active) {
    return g_variant_new_string (expected_theme);
  }
  return NULL; // Se virou falso, o outro botão emitirá o sinal dele enviando a string correta
}

// Callback global que gerencia o AdwStyleManager do sistema
static void
on_color_scheme_changed (GSettings   *settings,
                         const gchar *key,
                         gpointer     user_data)
{
  gchar *scheme_val = g_settings_get_string (settings, "color-scheme");
  AdwStyleManager *style_manager = adw_style_manager_get_default ();

  // g_message ("Aplicando tema via AdwStyleManager: %s", scheme_val);

  if (g_strcmp0 (scheme_val, "prefer-light") == 0) {
    //adw_style_manager_set_color_scheme (style_manager, ADW_COLOR_SCHEME_PREFER_LIGHT);
    adw_style_manager_set_color_scheme (style_manager, ADW_COLOR_SCHEME_FORCE_LIGHT);
  } else if (g_strcmp0 (scheme_val, "prefer-dark") == 0) {
    // adw_style_manager_set_color_scheme (style_manager, ADW_COLOR_SCHEME_PREFER_DARK);
    adw_style_manager_set_color_scheme (style_manager, ADW_COLOR_SCHEME_FORCE_DARK);
  } else {
    // Retorna para o padrão automático sincronizado com o sistema operacional (GNOME / Windows)
    adw_style_manager_set_color_scheme (style_manager, ADW_COLOR_SCHEME_DEFAULT);
  }

  g_free (scheme_val);
}


static gboolean
import_zefania_xml_file (const gchar *xml_path)
{
  if (xml_path == NULL) return FALSE;
  if (!g_str_has_suffix (xml_path, ".xml") && !g_str_has_suffix (xml_path, ".XML"))
    return FALSE;

  g_autofree gchar *db_f = tools_database_get_caminho_db_final ();
  g_autofree gchar *py_script = g_strdup_printf (
    "python3 -c \"import sqlite3, xml.etree.ElementTree as ET, os\n"
    "db = '%s'\n"
    "xml_file = '%s'\n"
    "conn = sqlite3.connect(db)\n"
    "cur = conn.cursor()\n"
    "tree = ET.parse(xml_file)\n"
    "root = tree.getroot()\n"
    "ver_name = root.attrib.get('biblename') or os.path.splitext(os.path.basename(xml_file))[0].replace('_', ' ')\n"
    "cur.execute('SELECT id FROM bibleVersion WHERE version=?', (ver_name,))\n"
    "row = cur.fetchone()\n"
    "if not row:\n"
    "    cur.execute('SELECT COALESCE(MAX(id), 0) + 1 FROM bibleVersion')\n"
    "    ver_id = cur.fetchone()[0]\n"
    "    cur.execute(\\\"INSERT INTO bibleVersion (id, locale, version) VALUES (?, 'pt_BR', ?)\\\", (ver_id, ver_name))\n"
    "else:\n"
    "    ver_id = row[0]\n"
    "cur.execute('DELETE FROM bible WHERE version_id=?', (ver_id,))\n"
    "cur.execute('SELECT COALESCE(MAX(id), 0) + 1 FROM bibleRef')\n"
    "next_ref = cur.fetchone()[0]\n"
    "cur.execute('SELECT COALESCE(MAX(id), 0) + 1 FROM bibleCi')\n"
    "next_ci = cur.fetchone()[0]\n"
    "cur.execute('SELECT COALESCE(MAX(id), 0) + 1 FROM bible')\n"
    "next_v = cur.fetchone()[0]\n"
    "cur.execute('SELECT bNumber FROM bibleRef')\n"
    "existing_refs = {r[0] for r in cur.fetchall()}\n"
    "seen = set()\n"
    "rows = []\n"
    "for book in tree.findall('.//BIBLEBOOK'):\n"
    "    bnum = int(book.attrib['bnumber'])\n"
    "    bname = book.attrib['bname'].strip()\n"
    "    bsname = book.attrib.get('bsname', bname[:3]).strip()\n"
    "    if bnum >= 100:\n"
    "        if bname.lower() in seen: continue\n"
    "        seen.add(bname.lower())\n"
    "    if bnum > 66 and bnum not in existing_refs:\n"
    "        cur.execute(\\\"INSERT INTO bibleRef (id, locale, bNumber, bName, bsName) VALUES (?, 'pt_BR', ?, ?, ?)\\\", (next_ref, bnum, bname, bsname))\n"
    "        next_ref += 1\n"
    "        existing_refs.add(bnum)\n"
    "    for chap in book.findall('CHAPTER'):\n"
    "        cnum = int(chap.attrib['cnumber'])\n"
    "        verses = chap.findall('VERS')\n"
    "        if not verses: continue\n"
    "        if bnum > 66:\n"
    "            cur.execute('SELECT 1 FROM bibleCi WHERE bNumber=? AND cNumber=?', (bnum, cnum))\n"
    "            if not cur.fetchone():\n"
    "                cur.execute('INSERT INTO bibleCi (id, bNumber, cNumber, vCount) VALUES (?, ?, ?, ?)', (next_ci, bnum, cnum, len(verses)))\n"
    "                next_ci += 1\n"
    "        for vers in verses:\n"
    "            vnum = int(vers.attrib['vnumber'])\n"
    "            vtxt = (vers.text or '').strip()\n"
    "            if vtxt:\n"
    "                rows.append((next_v, 'pt_BR', bnum, cnum, vnum, vtxt, ver_id))\n"
    "                next_v += 1\n"
    "cur.executemany('INSERT OR REPLACE INTO bible (id, locale, bNumber, cNumber, vNumber, vText, version_id) VALUES (?, ?, ?, ?, ?, ?, ?)', rows)\n"
    "cur.execute('DELETE FROM cacheTab')\n"
    "cur.execute('DELETE FROM cacheSearch')\n"
    "conn.commit()\n"
    "conn.close()\n"
    "print('IMPORT_OK:', ver_name, len(rows))\n"
    "\"",
    db_f, xml_path
  );

  g_autofree gchar *out = NULL;
  gint exit_status = 0;
  if (g_spawn_command_line_sync (py_script, &out, NULL, &exit_status, NULL) && exit_status == 0) {
    g_message ("Zefania XML importado: %s", out ? out : "OK");
    return TRUE;
  }
  return FALSE;
}

/* --- CALLBACKS DO DIALOG DE IMPORTAÇÃO --- */
static void
on_import_file_selected (GObject      *source_object,
                         GAsyncResult *res,
                         gpointer      user_data)
{
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  GError *error = NULL;
  GFile *file = gtk_file_dialog_open_finish (dialog, res, &error);

  if (file != NULL) {
    gchar *path = g_file_get_path (file);
    if (import_zefania_xml_file (path)) {
      g_free (path);
      g_object_unref (file);
      if (BIBLE_IS_PREFERENCES_DIALOG (user_data)) {
        adw_preferences_dialog_add_toast (
          ADW_PREFERENCES_DIALOG (user_data),
          adw_toast_new (_("Bíblia XML importada com sucesso! Reabra as Preferências para selecionar."))
        );
      }
      return;
    }
    BibleImportExport *window_ie = bible_import_export_new_by_import ( ADW_APPLICATION (g_application_get_default ()), path);

    /* TODO: Create Windows configure import File and preload... */
    //tools_ie_backup_import (path,
    //                        bible_application_get_context ( BIBLE_APPLICATION (g_application_get_default ()) ),
    //                        &error);


    gtk_window_present ( GTK_WINDOW (window_ie) );

    g_free (path);
    g_object_unref (file);
  } else {
    if (error->code != GTK_DIALOG_ERROR_DISMISSED) {
      g_warning ("Erro ao selecionar arquivo de importação: %s", error->message);
    }
    g_clear_error (&error);
  }
}

static void
on_btn_import_clicked (BiblePreferencesDialog *self,
                       GtkButton              *button)
{
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  GtkFileFilter *filter, *filterdef;
  GListStore *filters;
  gtk_file_dialog_set_title (dialog, _("Select BackUP file (.zip) or (.bible)"));

  /* Cria um filtro para exibir apenas arquivos .bible, Crie essa nova extensão,
   * ainda preciso declarar ela, para que o usuario consiga compartilhar com
   * mais facilidades ... */
  filterdef = gtk_file_filter_new ();
  gtk_file_filter_set_name (filterdef, _("Bible Study Archives (*.bible)"));
  gtk_file_filter_add_suffix (filterdef, "bible");

  /* Cria um filtro para exibir apenas arquivos .zip */
  filter = gtk_file_filter_new ();
  gtk_file_filter_set_name (filter, _("ZIP files (*.zip)"));
  gtk_file_filter_add_suffix (filter, "zip");

  /* Cria um filtro para exibir arquivos Zefania XML (.xml) */
  GtkFileFilter *filterxml = gtk_file_filter_new ();
  gtk_file_filter_set_name (filterxml, _("Arquivos Zefania XML (*.xml)"));
  gtk_file_filter_add_suffix (filterxml, "xml");

  filters = g_list_store_new (GTK_TYPE_FILE_FILTER);
  g_list_store_append (filters, filterdef);
  g_list_store_append (filters, filter);
  g_list_store_append (filters, filterxml);
  g_object_unref (filterxml);
  gtk_file_dialog_set_filters (dialog, G_LIST_MODEL (filters));

  /* Abre o diálogo passando o Dialog atual como janela pai */
  gtk_file_dialog_open (dialog,
                        GTK_WINDOW (gtk_widget_get_root (GTK_WIDGET (self))),
                        NULL,
                        on_import_file_selected,
                        self);

  g_object_unref (filters);
  g_object_unref (filter);
  g_object_unref (dialog);
}

/* --- CALLBACKS DO DIALOG DE EXPORTAÇÃO --- */
static void
on_export_file_selected (GObject      *source_object,
                         GAsyncResult *res,
                         gpointer      user_data)
{
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  GError *error = NULL;
  GFile *file = gtk_file_dialog_save_finish (dialog, res, &error);

  if (file != NULL) {
    gchar *path = g_file_get_path (file);
    // g_print ("Destino selecionado para exportação: %s\n", path);

    /* TODO: Chame sua função GLib/Zlib aqui para salvar os dados no caminho 'path' */
    BibleImportExport *window_ie = bible_import_export_new_by_export ( ADW_APPLICATION (g_application_get_default ()), path);

    //tools_ie_backup_export (path,
    //                        bible_application_get_context ( BIBLE_APPLICATION (g_application_get_default ()) ),
    //                        &error);

    gtk_window_present ( GTK_WINDOW (window_ie) );

    g_free (path);
    g_object_unref (file);
  } else {
    if (error->code != GTK_DIALOG_ERROR_DISMISSED) {
      g_warning ("Erro ao selecionar destino de exportação: %s", error->message);
    }
    g_clear_error (&error);
  }
}

static void
on_btn_export_clicked (BiblePreferencesDialog *self,
                       GtkButton              *button)
{
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  gtk_file_dialog_set_title (dialog, _("Export BackUP"));
  gtk_file_dialog_set_initial_name (dialog, _("HolyBible.bible"));

  /* Abre o diálogo em modo de salvamento */
  gtk_file_dialog_save (dialog,
                        GTK_WINDOW (gtk_widget_get_root (GTK_WIDGET (self))),
                        NULL,
                        on_export_file_selected,
                        self);

  g_object_unref (dialog);
}

static gboolean
font_mapping_get (GValue   *value,
                  GVariant *variant,
                  gpointer  user_data)
{
  GSettings *settings = G_SETTINGS (user_data);

  // Coleta as duas chaves isoladas do GSettings
  gchar *family = g_settings_get_string (settings, "font-family");
  gint size = g_settings_get_int (settings, "font-size");

  // Cria a descrição unificada que o GtkFontDialogButton espera
  PangoFontDescription *desc = pango_font_description_new ();
  pango_font_description_set_family (desc, family);
  pango_font_description_set_size (desc, size * PANGO_SCALE); // Escala pango (pontos * 1024)

  g_value_set_boxed (value, desc);

  pango_font_description_free (desc);
  g_free (family);
  return TRUE;
}

static GVariant *
font_mapping_set (const GValue       *value,
                  const GVariantType *expected_type,
                  gpointer            user_data)
{
  GSettings *settings = G_SETTINGS (user_data);
  PangoFontDescription *desc = g_value_get_boxed (value);

  if (desc) {
    const gchar *family = pango_font_description_get_family (desc);
    gint size = pango_font_description_get_size (desc) / PANGO_SCALE;

    // Como o g_settings_bind_with_mapping só atualiza nativamente uma chave por vez,
    // interceptamos o valor e salvamos a SEGUNDA chave manualmente aqui.
    g_settings_set_int (settings, "font-size", size);

    // Retornamos o GVariant da PRIMEIRA chave (font-family) exigido pelo fluxo do bind
    return g_variant_new_string (family ? family : "Sans");
  }

  return g_variant_new_string ("Sans");
}

static gboolean
justification_mapping (GValue   *value,
                       GVariant *variant,
                       gpointer  user_data)
{
    gint schema_val = g_variant_get_int32 (variant);
    guint ui_index = 0;

    // Traduz do GSchema (0=Left, 1=Right, 2=Center, 3=Fill) para o XML (0=Left, 1=Center, 2=Right, 3=Fill)
    if (schema_val == 0) ui_index = 0;      // Left
    else if (schema_val == 2) ui_index = 1; // Center
    else if (schema_val == 1) ui_index = 2; // Right
    else if (schema_val == 3) ui_index = 3; // Fill

    g_value_set_uint (value, ui_index);
    return TRUE;
}

static GVariant *
justification_mapping_reverse (const GValue       *value,
                               const GVariantType *expected_type,
                               gpointer            user_data)
{
    guint ui_index = g_value_get_uint (value);
    gint schema_val = 0;

    // Traduz de volta do XML para o formato do GSchema
    if (ui_index == 0) schema_val = 0;      // Left
    else if (ui_index == 1) schema_val = 2; // Center
    else if (ui_index == 2) schema_val = 1; // Right
    else if (ui_index == 3) schema_val = 3; // Fill

    return g_variant_new_int32 (schema_val);
}

static void
bible_preferences_dialog_dispose (GObject *object)
{
    BiblePreferencesDialog *self = BIBLE_PREFERENCES_DIALOG (object);
    g_clear_object (&self->settings);
    G_OBJECT_CLASS (bible_preferences_dialog_parent_class)->dispose (object);
}

static void
on_btn_apply_version_clicked (GtkButton *button, gpointer user_data) {
  BiblePreferencesDialog *self = BIBLE_PREFERENCES_DIALOG (user_data);
  GObject *selected_item = adw_combo_row_get_selected_item (self->combo_versions);

  if (selected_item != NULL) {
    Version *version = BIBLE_VERSION (selected_item);
    gint vid = bible_version_get_id (version);

    g_settings_set_int (self->settings, "locale-version", vid);
    if (g_strcmp0 (bible_version_get_locale (version), "default") != 0)
      g_settings_set_string (self->settings, "locale", bible_version_get_locale (version));
    g_settings_sync ();

    /* 1. Descobre o livro e capítulo atual antes de limpar o cache */
    gint cur_b = 1, cur_c = 1;
    g_autofree gchar *db_f = tools_database_get_caminho_db_final ();
    g_autofree gchar *q_cmd = g_strdup_printf (
      "sqlite3 \"%s\" \"SELECT bNumber, cNumber FROM cacheTab ORDER BY id DESC LIMIT 1;\"", db_f
    );
    g_autofree gchar *out = NULL;
    if (g_spawn_command_line_sync (q_cmd, &out, NULL, NULL, NULL) && out != NULL && *g_strstrip (out) != '\0') {
      gchar **parts = g_strsplit (g_strstrip (out), "|", 2);
      if (parts[0] && parts[1]) {
        if (atoi (parts[0]) > 0) cur_b = atoi (parts[0]);
        if (atoi (parts[1]) > 0) cur_c = atoi (parts[1]);
      }
      g_strfreev (parts);
    }

    /* 2. Limpa todo o cache da tradução anterior no banco SQLite */
    g_autofree gchar *clr_cmd = g_strdup_printf (
      "sqlite3 \"%s\" \"DELETE FROM cacheTab; DELETE FROM cacheSearch;\"", db_f
    );
    g_spawn_command_line_sync (clr_cmd, NULL, NULL, NULL, NULL);

    /* 3. Limpa os widgets antigos da tela de leitura e abre o capítulo na nova tradução */
    GList *wins = gtk_application_get_windows (GTK_APPLICATION (g_application_get_default ()));
    for (GList *l = wins; l != NULL; l = l->next) {
      if (BIBLE_IS_WINDOW (l->data)) {
        BibleWindow *bwin = BIBLE_WINDOW (l->data);
        GtkBox *box = bible_window_get_box_reading_content (bwin);
        if (box != NULL) {
          GtkWidget *child;
          while ((child = gtk_widget_get_first_child (GTK_WIDGET (box))) != NULL) {
            gtk_box_remove (box, child);
          }
        }
        bible_window_populate_desktop (bwin);

        g_autoptr(GOrmQuery) bq = g_orm_query_new ();
        GValue bv = G_VALUE_INIT;
        g_value_init (&bv, G_TYPE_UINT);
        g_value_set_uint (&bv, (guint)cur_b);
        bq = g_orm_query_filter (bq, "bNumber", "=", &bv, NULL);

        GValue lv = G_VALUE_INIT;
        g_value_init (&lv, G_TYPE_STRING);
        g_value_set_string (&lv, tools_locale_get_default ());
        bq = g_orm_query_filter (bq, "locale", "=", &lv, NULL);

        GPtrArray *bks = g_orm_models_filter (BIBLE_TYPE_BOOK, bq, NULL, bible_window_get_context (bwin));
        if (bks != NULL && bks->len > 0) {
          bible_window_open_verses (bwin, g_ptr_array_index (bks, 0), (guint)cur_c, 1);
        }
        g_value_unset (&bv);
        g_value_unset (&lv);
        break;
      }
    }
  }
  adw_dialog_close (ADW_DIALOG (self));
}

static void
on_btn_remove_version_clicked (GtkButton *button, gpointer user_data) {
  BiblePreferencesDialog *self = BIBLE_PREFERENCES_DIALOG (user_data);
  GObject *selected_item = adw_combo_row_get_selected_item (self->combo_versions);
  if (selected_item == NULL) return;
  Version *ver = BIBLE_VERSION (selected_item);
  gint vid = bible_version_get_id (ver);
  if (vid <= 0) return;

  g_autofree gchar *db_f = tools_database_get_caminho_db_final ();
  g_autofree gchar *del_cmd = g_strdup_printf (
    "sqlite3 \"%s\" \"DELETE FROM bible WHERE version_id=%d; DELETE FROM bibleVersion WHERE id=%d; DELETE FROM cacheTab; DELETE FROM cacheSearch; VACUUM;\"",
    db_f, vid, vid
  );
  g_spawn_command_line_sync (del_cmd, NULL, NULL, NULL, NULL);

  GList *wins = gtk_application_get_windows (GTK_APPLICATION (g_application_get_default ()));
  for (GList *l = wins; l != NULL; l = l->next) {
    if (BIBLE_IS_WINDOW (l->data)) {
      bible_window_populate_desktop (BIBLE_WINDOW (l->data));
      bible_window_reload (BIBLE_WINDOW (l->data));
      break;
    }
  }
  adw_dialog_close (ADW_DIALOG (self));
}

static void
bible_preferences_dialog_class_init (BiblePreferencesDialogClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = bible_preferences_dialog_dispose;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH"bible-preferences.ui");

  // Vincula os IDs do XML apontando diretamente para a struct principal do objeto
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, scrolled_themes);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, btn_theme_system);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, btn_theme_light);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, btn_theme_dark);

  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, toggle_justification);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, btn_font);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, row_font_family);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, row_font_size);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, toggle_search_view);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, row_search_limit);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, row_locale);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, combo_versions);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, btn_apply_version);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, btn_remove_version);

  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, btn_import);
  gtk_widget_class_bind_template_child (widget_class, BiblePreferencesDialog, btn_export);
}

static void
bible_preferences_dialog_init (BiblePreferencesDialog *self)
{
  GListStore *store;
  g_autoptr (GOrmQuery) query = NULL;
  GError *error=NULL;
  GtkExpression *expression;

  gtk_widget_init_template (GTK_WIDGET (self));

  /* Conecta os sinais de clique nos botões import/export */
  g_signal_connect_swapped (self->btn_import, "clicked", G_CALLBACK (on_btn_import_clicked), self);
  g_signal_connect_swapped (self->btn_export, "clicked", G_CALLBACK (on_btn_export_clicked), self);

  self->settings = g_settings_new (APPLICATION_ID);

  g_settings_bind_with_mapping (self->settings, "justification",
                                self->toggle_justification, "active",
                                G_SETTINGS_BIND_DEFAULT,
                                justification_mapping,
                                justification_mapping_reverse,
                                NULL, NULL);

  g_settings_bind_with_mapping (self->settings, "justification",
                                self->toggle_justification, "active",
                                G_SETTINGS_BIND_DEFAULT,
                                justification_mapping,
                                justification_mapping_reverse,
                                NULL, NULL);

  g_settings_bind_with_mapping (self->settings, "font-family", // Chave principal monitorada
                                self->btn_font, "font-desc",   // Propriedade do Widget
                                G_SETTINGS_BIND_DEFAULT,
                                font_mapping_get,
                                font_mapping_set,
                                self->settings, NULL); // Passa o settings como user_data

  g_settings_bind (self->settings, "font-family",
                   self->row_font_family, "text",
                   G_SETTINGS_BIND_DEFAULT);

  g_settings_bind (self->settings, "font-size",
                   self->row_font_size, "value",
                   G_SETTINGS_BIND_DEFAULT);

  g_settings_bind (self->settings, "locale",
                   self->row_locale, "text",
                   G_SETTINGS_BIND_DEFAULT);

  g_settings_bind (self->settings, "search-view",
                   self->toggle_search_view, "active-name",
                   G_SETTINGS_BIND_DEFAULT);

  // Bind do Limite de Resultados (Int Direto)
  g_settings_bind (self->settings, "search-limit",
                   self->row_search_limit, "value",
                   G_SETTINGS_BIND_DEFAULT);

  query = g_orm_query_new ();
  store = g_orm_models_filter_get_store (BIBLE_TYPE_VERSION, query, tools_context_get_default (), &error);

  if (store){
    Version *defv = bible_version_new ();
    bible_version_set_version (defv, _("DEFAULT"));
    bible_version_set_locale (defv, "default");

    g_list_store_insert (store, 0, defv);
    adw_combo_row_set_model(self->combo_versions, G_LIST_MODEL(store));
    g_object_unref(store);

    select_combo_per_version (self->combo_versions, (guint)g_settings_get_int (self->settings, "locale-version") );
  }

  expression = gtk_property_expression_new(BIBLE_TYPE_VERSION, NULL, "version");
  adw_combo_row_set_expression(self->combo_versions, expression);

  g_signal_connect(self->combo_versions, "notify::selected-item", G_CALLBACK(on_combo_row_selected), self);
  g_signal_connect(self->btn_apply_version, "clicked", G_CALLBACK(on_btn_apply_version_clicked), self);
  g_signal_connect(self->btn_remove_version, "clicked", G_CALLBACK(on_btn_remove_version_clicked), self);

  g_settings_bind_with_mapping (self->settings, "color-scheme",
                                self->btn_theme_system, "active",
                                G_SETTINGS_BIND_DEFAULT,
                                theme_button_mapping_get,
                                theme_button_mapping_set,
                                (gpointer) "default", NULL);

  g_settings_bind_with_mapping (self->settings, "color-scheme",
                                  self->btn_theme_light, "active",
                                  G_SETTINGS_BIND_DEFAULT,
                                  theme_button_mapping_get,
                                  theme_button_mapping_set,
                                  (gpointer) "prefer-light", NULL);

  g_settings_bind_with_mapping (self->settings, "color-scheme",
                                  self->btn_theme_dark, "active",
                                  G_SETTINGS_BIND_DEFAULT,
                                  theme_button_mapping_get,
                                  theme_button_mapping_set,
                                  (gpointer) "prefer-dark", NULL);

  // Conecta o evento de alteração ao gerenciador do Adwaita
  g_signal_connect (self->settings, "changed::color-scheme",
                    G_CALLBACK (on_color_scheme_changed), NULL);

  // Atualiza o tema imediatamente ao abrir o preferências
  // on_color_scheme_changed (self->settings, "color-scheme", NULL);

  if (self->scrolled_themes){
    GtkWidget *child = gtk_widget_get_first_child(gtk_widget_get_parent (gtk_widget_get_parent ( GTK_WIDGET(self->scrolled_themes) )));
    while (child != NULL) {
      const char *name = gtk_buildable_get_buildable_id (GTK_BUILDABLE (child));

      if (name && g_strcmp0 (name, "title_box") == 0) {
        gtk_widget_set_visible (child, FALSE);
        break;
      }

      child = gtk_widget_get_next_sibling (child);
    }
  }
}

AdwDialog *
bible_preferences_dialog_new (void)
{
    AdwDialog *dialog = ADW_DIALOG(g_object_new (bible_preferences_dialog_get_type (), NULL));
    // gtk_window_set_transient_for (GTK_WINDOW (dialog), parent);
    return dialog;
}

void
bible_preferences_dialog_focus_locale (BiblePreferencesDialog *preferences)
{
  adw_preferences_dialog_set_visible_page_name ( ADW_PREFERENCES_DIALOG(preferences), "advanced" );

  gtk_widget_grab_focus (GTK_WIDGET (preferences->row_locale));
}

static void
select_combo_per_version (AdwComboRow *combo_row, guint version_alvo) {
  GListModel *model = adw_combo_row_get_model(combo_row);
  guint n_items;

  if (model == NULL) return;

  n_items = g_list_model_get_n_items(model);

  for (guint i = 0; i < n_items; i++) {
    gpointer item = g_list_model_get_item(model, i);
    Version *version = BIBLE_VERSION(item);

    if (bible_version_get_id (version) == version_alvo) {
      adw_combo_row_set_selected(combo_row, i);

      g_object_unref(item);
      return;
    }

    g_object_unref(item);
  }
}


static void
on_combo_row_selected (GObject *combo_row, GParamSpec *pspec, gpointer user_data) {
  BiblePreferencesDialog *self = BIBLE_PREFERENCES_DIALOG (user_data);
  GObject *selected_item = adw_combo_row_get_selected_item (ADW_COMBO_ROW(combo_row));

  g_return_if_fail (self != NULL && self->settings != NULL);

  if (selected_item != NULL) {
    Version *version = BIBLE_VERSION(selected_item);
    gint vid = bible_version_get_id (version);

    g_settings_set_int (self->settings, "locale-version", vid);
    if (g_strcmp0 (bible_version_get_locale (version), "default") != 0)
      g_settings_set_string (self->settings, "locale", bible_version_get_locale (version));

    /* Limpa cache de abas e pesquisas da versão anterior no banco SQLite */
    g_autofree gchar *db_f = tools_database_get_caminho_db_final ();
    g_autofree gchar *clr_cmd = g_strdup_printf (
      "sqlite3 \"%s\" \"DELETE FROM cacheTab; DELETE FROM cacheSearch;\"", db_f
    );
    g_spawn_command_line_sync (clr_cmd, NULL, NULL, NULL, NULL);

    /* Atualiza imediatamente a janela principal (lista de livros e texto de leitura) */
    GList *wins = gtk_application_get_windows (GTK_APPLICATION (g_application_get_default ()));
    for (GList *l = wins; l != NULL; l = l->next) {
      if (BIBLE_IS_WINDOW (l->data)) {
        BibleWindow *bwin = BIBLE_WINDOW (l->data);
        bible_window_populate_desktop (bwin);
        bible_window_reload (bwin);
        break;
      }
    }
  }
}

/* Função callback necessária para converter o enum de justificação (GtkJustification) no combo row
static gboolean
justification_mapping (GValue   *value,
                       GVariant *variant,
                       gpointer  user_data)
{
    g_value_set_uint (value, g_variant_get_int32 (variant));
    return TRUE;
}

static GVariant *
justification_mapping_reverse (const GValue       *value,
                               const GVariantType *expected_type,
                               gpointer            user_data)
{
    return g_variant_new_int32 (g_value_get_uint (value));
}
*/

/*
AdwDialog *
create_preferences_dialog (GtkWindow *parent, GSettings *settings)
{
    // 1. Instancia o diálogo de preferências principal
    AdwDialog *dialog = adw_preferences_dialog_new ();
    //gtk_window_set_transient_for (GTK_WINDOW (dialog), parent);

    // 2. Cria a página principal de configurações
    AdwPreferencesPage *page = ADW_PREFERENCES_PAGE (adw_preferences_page_new ());
    adw_preferences_page_set_title (page, "Aparência");
    adw_preferences_page_set_icon_name (page, "preferences-desktop-theme-symbolic");
    adw_preferences_dialog_add (ADW_PREFERENCES_DIALOG (dialog), page);

    // =========================================================================
    // GRUPO 1: CONFIGURAÇÕES DE TEXTO
    // =========================================================================
    AdwPreferencesGroup *group_text = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
    adw_preferences_group_set_title (group_text, "Formatação do Texto");
    adw_preferences_page_add (page, group_text);

    // Item: Justificação (Alinhamento) utilizando um Combo Row (GtkJustification)
    AdwComboRow *row_justification = ADW_COMBO_ROW (adw_combo_row_new ());
    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row_justification), "Alinhamento");

    const char *justification_options[] = { "Esquerda", "Direita", "Centro", "Justificado", NULL };
    adw_combo_row_set_model (row_justification, G_LIST_MODEL (gtk_string_list_new (justification_options)));
    adw_preferences_group_add (group_text, GTK_WIDGET (row_justification));

    // Bind da Justificação (Mapeamento customizado de GSettings Int para Combo Row Selected)
    g_settings_bind_with_mapping (settings, "justification",
                                  row_justification, "selected",
                                  G_SETTINGS_BIND_DEFAULT,
                                  justification_mapping,
                                  justification_mapping_reverse,
                                  NULL, NULL);

    // =========================================================================
    // GRUPO 2: FONTES
    // =========================================================================
    AdwPreferencesGroup *group_font = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
    adw_preferences_group_set_title (group_font, "Tipografia");
    adw_preferences_page_add (page, group_font);

    // Item: Família da Fonte utilizando uma caixa de texto simples
    AdwEntryRow *row_font_family = ADW_ENTRY_ROW (adw_entry_row_new ());
    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row_font_family), "Família da Fonte");
    adw_preferences_group_add (group_font, GTK_WIDGET (row_font_family));

    // Bind da Família da Fonte (String -> Text)
    g_settings_bind (settings, "font-family",
                     row_font_family, "text",
                     G_SETTINGS_BIND_DEFAULT);

    // Item: Tamanho da Fonte utilizando um Seletor Numérico (SpinRow)
    AdwSpinRow *row_font_size = ADW_SPIN_ROW (adw_spin_row_new_with_range (6, 72, 1));
    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row_font_size), "Tamanho da Fonte");
    adw_preferences_group_add (group_font, GTK_WIDGET (row_font_size));

    // Bind do Tamanho da Fonte (Int -> Value)
    g_settings_bind (settings, "font-size",
                     row_font_size, "value",
                     G_SETTINGS_BIND_DEFAULT);

    // =========================================================================
    // GRUPO 3: REGIONALIZAÇÃO (LOCALE)
    // =========================================================================
    AdwPreferencesGroup *group_locale = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
    adw_preferences_group_set_title (group_locale, "Idioma");
    adw_preferences_page_add (page, group_locale);

    // Item: Localidade / Idioma
    AdwEntryRow *row_locale = ADW_ENTRY_ROW (adw_entry_row_new ());
    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row_locale), "Código do Idioma (Locale)");
    adw_preferences_group_add (group_locale, GTK_WIDGET (row_locale));

    // Bind do Locale (String -> Text)
    g_settings_bind (settings, "locale",
                     row_locale, "text",
                     G_SETTINGS_BIND_DEFAULT);

    return dialog;
}
*/
