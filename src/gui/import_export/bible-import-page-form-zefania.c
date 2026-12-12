/* bible-import-page-form-zefania.c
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

#include "bible-import-page-form-zefania.h"

#include "../../tools/xml-zefania.h"
#include "../../tools/tools_locale.h"

#include "../../models/bibleVersion.h"

struct _BibleImportFormZefania
{
  AdwNavigationPage parent_instance;

  AdwToastOverlay *toast_overlay;

  AdwEntryRow     *version_name;
  AdwEntryRow     *version_locale;
  AdwEntryRow     *version_code;
  AdwSpinRow      *version_oars;
  //AdwEntryRow     *;

  AdwSwitchRow    *switch_ignore_notes;

  AdwSwitchRow    *switch_overwrite;
  AdwSwitchRow    *switch_ignore_warnings;
  AdwEntryRow     *entry_module;
  AdwEntryRow     *entry_model;

  GtkButton       *btn_save;
  GtkButton       *btn_save_and_close;

  GObject *data;
  Version *version;
};

G_DEFINE_TYPE (BibleImportFormZefania, bible_import_form_zefania, ADW_TYPE_NAVIGATION_PAGE)

enum {
  PROP_DATA = 1,
  N_PROPERTIES
};

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };

static void on_toast_fixme_clicked (BibleImportFormZefania *self);

static void
on_btn_save_clicked (BibleImportFormZefania *self,
                     GtkButton              *button);
static void
on_btn_save_and_close_clicked (BibleImportFormZefania *self,
                               GtkButton              *button);

static void
bible_import_form_zefania_get_property (GObject *object, guint property_id, GValue *value, GParamSpec *pspec)
{
  BibleImportFormZefania *self = BIBLE_IMPORT_FORM_ZEFANIA (object);
  switch (property_id) {
    case PROP_DATA: g_value_set_object (value, self->data); break;
    default: G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec); break;
  }
}

static void
bible_import_form_zefania_set_property (GObject *object, guint property_id, const GValue *value, GParamSpec *pspec)
{
  BibleImportFormZefania *self = BIBLE_IMPORT_FORM_ZEFANIA (object);
  switch (property_id) {
    case PROP_DATA:
      self->data = g_value_get_object (value);
      break;
    default: G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec); break;
  }
}

static void
bible_import_form_zefania_finalize (GObject *object)
{
  BibleImportFormZefania *self = BIBLE_IMPORT_FORM_ZEFANIA (object);

  if (self->data)
    g_object_unref (self->data);

  G_OBJECT_CLASS (bible_import_form_zefania_parent_class)->finalize (object);
}

static void
bible_import_form_zefania_class_init (BibleImportFormZefaniaClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->get_property = bible_import_form_zefania_get_property;
  object_class->set_property = bible_import_form_zefania_set_property;
  object_class->finalize     = bible_import_form_zefania_finalize;

  obj_properties[PROP_DATA] = g_param_spec_object ("data", "data", "Data", G_TYPE_OBJECT, G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-import-page-form-zefania.ui");

  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, toast_overlay);

  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, version_name);
  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, version_locale);
  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, version_code);
  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, version_oars);

  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, switch_ignore_notes);

  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, switch_overwrite);
  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, switch_ignore_warnings);
  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, entry_module);
  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, entry_model);

  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, btn_save);
  gtk_widget_class_bind_template_child (widget_class, BibleImportFormZefania, btn_save_and_close);
}


static void
bible_import_form_zefania_init (BibleImportFormZefania *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  self->data = NULL;
  self->version = NULL;

  g_signal_connect_swapped (self->btn_save, "clicked", G_CALLBACK (on_btn_save_clicked), self);
  g_signal_connect_swapped (self->btn_save_and_close, "clicked", G_CALLBACK (on_btn_save_and_close_clicked), self);
}

void
bible_import_form_zefania_set_data (BibleImportFormZefania *self, GObject *data)
{
  if (self->data)
    g_object_unref (self->data);

  if (data)
    self->data = g_object_ref(data);
  else
    self->data = NULL;

  bible_import_form_zefania_update_ui (self);
}

void
bible_import_form_zefania_update_ui (BibleImportFormZefania *self)
{
  GObject *data = NULL;
  gchar *modulo = NULL;
  gchar *modelo = NULL;
  gboolean overwrite = FALSE;
  gboolean ignore_warnings = FALSE;
  gboolean ignore_notes = FALSE;

  if (self->data == NULL) return;

  g_object_get (self->data, "data", &data, NULL);

  g_object_get (self->data, "modelo", &modelo,
                            "modulo", &modulo,
                            "overwrite", &overwrite,
                            "ignore_warnings", &ignore_warnings,
                            "ignore_notes", &ignore_notes,
                            NULL);


  gtk_editable_set_text (GTK_EDITABLE(self->entry_module), modulo );
  gtk_editable_set_text (GTK_EDITABLE(self->entry_model), modelo);

  adw_switch_row_set_active (self->switch_overwrite, overwrite);
  adw_switch_row_set_active (self->switch_ignore_warnings, ignore_warnings);
  adw_switch_row_set_active (self->switch_ignore_notes, ignore_notes);

  if ( data!=NULL && ZEFANIA_IS_FILE (data) ){
    GError *error = NULL;

    if (zefania_file_open (ZEFANIA_FILE (data), &error)){
      self->version = zefania_file_get_version ( ZEFANIA_FILE (data), FALSE );

      if (self->version){
        const gchar *locale_text = bible_version_get_locale (self->version);

        gtk_editable_set_text (GTK_EDITABLE(self->version_name),   bible_version_get_version (self->version) );
        gtk_editable_set_text (GTK_EDITABLE(self->version_code),   bible_version_get_code (self->version) );

        if (!tools_locale_validade(locale_text)) {
          g_autofree gchar *text_toast = NULL;
          AdwToast *toast;

          text_toast = g_strdup_printf (_("The locale ‘%s’ is incorrect"), locale_text);
          toast = adw_toast_new (text_toast);

          // Define o tempo de exibição automática antes de sumir (ex: 5 segundos)
          adw_toast_set_timeout (toast, 10);

          // Configura o botão de ação rápida "To correct"
          adw_toast_set_button_label (toast, _("To correct") );

          // Conecta o clique do botão para focar no campo correto
          g_signal_connect_swapped (toast, "button-clicked", G_CALLBACK (on_toast_fixme_clicked), self);

          // Adiciona e exibe o toast na tela
          adw_toast_overlay_add_toast (self->toast_overlay, toast);
        }else
          gtk_editable_set_text (GTK_EDITABLE(self->version_locale), locale_text);
      }
    }
  }
}

static void
on_toast_fixme_clicked (BibleImportFormZefania *self)
{
  g_return_if_fail (BIBLE_IMPORT_FORM_ZEFANIA (self));

  gtk_widget_grab_focus (GTK_WIDGET (self->version_locale));
}

static void
on_btn_save_clicked (BibleImportFormZefania *self,
                     GtkButton              *button)
{
  gboolean overwrite       = FALSE;
  gboolean ignore_warnings = FALSE;
  gboolean ignore_notes    = FALSE;

  g_return_if_fail (self!=NULL);
  g_return_if_fail (self->version!=NULL);

  overwrite = adw_switch_row_get_active (self->switch_overwrite);
  ignore_warnings = adw_switch_row_get_active (self->switch_ignore_warnings);
  ignore_notes = adw_switch_row_get_active (self->switch_ignore_notes);

  g_object_set (self->data, "overwrite", overwrite,
                            "ignore_warnings", ignore_warnings,
                            "ignore_notes", ignore_notes,
                            NULL);

  bible_version_set_version (self->version, gtk_editable_get_text(GTK_EDITABLE(self->version_name)));
  bible_version_set_locale (self->version, gtk_editable_get_text(GTK_EDITABLE(self->version_locale)));
  bible_version_set_code (self->version, gtk_editable_get_text(GTK_EDITABLE(self->version_code)));

}

static void
on_btn_save_and_close_clicked (BibleImportFormZefania *self,
                               GtkButton              *button)
{
  GtkWidget *pai;

  g_return_if_fail (self!=NULL);

  on_btn_save_clicked (self, button);

  pai = gtk_widget_get_parent ( GTK_WIDGET (self) );
  adw_navigation_view_pop ( ADW_NAVIGATION_VIEW (pai) );
}
