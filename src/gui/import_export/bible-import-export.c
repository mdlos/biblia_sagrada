/* bible-import-export.c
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

#include "bible-import-export.h"
#include "bible-import-page-form-zefania.h"

#include "../tools/tools_context.h"
#include "../tools/tools_ie_zip.h"
#include "../tools/xml-zefania.h"

struct _BibleImportExport {
  AdwApplicationWindow parent_instance;

  /* Widgets vinculados do Template */
  AdwBanner       *notification_banner;
  GtkProgressBar  *progress_bar;
  GtkSpinner      *loading_spinner;
  AdwViewStack    *view_stack;
  GtkButton       *btn_go_import;
  GtkButton       *btn_go_export;

  /* Import */
  AdwNavigationView      *nav_view_import;
  BibleImportFormZefania *import_page_form_zefania;
  GtkButton              *import_btn_start;
  GtkColumnView          *table_models;
  GtkNoSelection         *selection_model;
  GtkColumnViewColumn    *coluna_selecionar;

  /* Export */
  GtkButton           *export_btn_start;
  GtkColumnView       *export_table_models;
  GtkColumnViewColumn *export_coluna_selecionar;
  GtkNoSelection      *export_selection_model;

  gchar *path;
};

G_DEFINE_FINAL_TYPE (BibleImportExport, bible_import_export, ADW_TYPE_APPLICATION_WINDOW)

static void on_import_btn_start_clicked (GtkButton *btn, gpointer user_data);
static void on_export_btn_start_clicked (GtkButton *btn, gpointer user_data);

static void on_btn_go_import_clicked (BibleImportExport *self, GtkButton *button);
static void on_btn_go_export_clicked (BibleImportExport *self, GtkButton *button);

static void on_selecionar_setup  (GtkSignalListItemFactory *factory, GtkListItem *list_item, gpointer user_data);
static void on_selecionar_bind   (GtkSignalListItemFactory *factory, GtkListItem *list_item, gpointer user_data);
static void on_selecionar_unbind (GtkSignalListItemFactory *factory, GtkListItem *list_item, gpointer user_data);

static void on_item_activated_cb (GtkColumnView *column_view,
                                  guint          position,
                                  gpointer       user_data);

static void bible_import_export_open_preload_import (BibleImportExport *self);
static void bible_import_export_open_preload_export (BibleImportExport *self);

static void
on_banner_button_clicked (AdwBanner *banner, gpointer user_data)
{
  // Oculta o banner com animação nativa do Libadwaita
  adw_banner_set_revealed (banner, FALSE);
}

static void
bible_import_export_dispose (GObject *object)
{
  gtk_widget_dispose_template (GTK_WIDGET (object), BIBLE_TYPE_IMPORT_EXPORT);

  G_OBJECT_CLASS (bible_import_export_parent_class)->dispose (object);
}

static void
bible_import_export_finalize (GObject *object)
{
  BibleImportExport *self = BIBLE_IMPORT_EXPORT (object);

  if (self->path)
    g_free (self->path);

  zefania_file_parser_cleanup ();

  G_OBJECT_CLASS (bible_import_export_parent_class)->finalize (object);
}

static void
bible_import_export_class_init (BibleImportExportClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = bible_import_export_finalize;
  object_class->dispose  = bible_import_export_dispose;

  g_type_ensure(BIBLE_TYPE_IMPORT_FORM_ZEFANIA);

  /* Aponta para o seu arquivo XML (carregado via GResource) */
  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH "bible-import-export.ui");

  /* Vincula os widgets do XML com as variáveis da estrutura do C */
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, notification_banner);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, progress_bar);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, loading_spinner);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, view_stack);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, btn_go_import);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, btn_go_export);

  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, nav_view_import);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, import_page_form_zefania);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, table_models);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, coluna_selecionar);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, import_btn_start);

  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, export_table_models);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, export_coluna_selecionar);
  gtk_widget_class_bind_template_child (widget_class, BibleImportExport, export_btn_start);

}

/* Inicializa a instância da janela (chamado ao criar a janela) */
static void
bible_import_export_init (BibleImportExport *self)
{
  //GObjectClass *obj_class = G_OBJECT_GET_CLASS (self);
  GtkListItemFactory *factory_c;

  gtk_widget_init_template (GTK_WIDGET (self));

  self->path = NULL;

  factory_c = gtk_signal_list_item_factory_new ();

  // Conecta os nossos callbacks em C aos sinais correspondentes
  g_signal_connect (factory_c, "setup",  G_CALLBACK (on_selecionar_setup),  NULL);
  g_signal_connect (factory_c, "bind",   G_CALLBACK (on_selecionar_bind),   NULL);
  g_signal_connect (factory_c, "unbind", G_CALLBACK (on_selecionar_unbind), NULL);

  // Aplica a factory criada em C diretamente na coluna carregada do template
  gtk_column_view_column_set_factory (self->coluna_selecionar, factory_c);
  gtk_column_view_column_set_factory (self->export_coluna_selecionar, factory_c);

  // Libera a referência local com segurança
  g_object_unref (factory_c);

  g_signal_connect (self->import_btn_start, "clicked", G_CALLBACK (on_import_btn_start_clicked), self);
  g_signal_connect (self->export_btn_start, "clicked", G_CALLBACK (on_export_btn_start_clicked), self);

  g_signal_connect_swapped (self->btn_go_import, "clicked", G_CALLBACK (on_btn_go_import_clicked), self);
  g_signal_connect_swapped (self->btn_go_export, "clicked", G_CALLBACK (on_btn_go_export_clicked), self);

  g_signal_connect (self->notification_banner, "button-clicked", G_CALLBACK (on_banner_button_clicked), NULL);
}

/* Função construtora para instanciar a janela */
BibleImportExport *
bible_import_export_new (AdwApplication *app)
{
  zefania_file_parser_init ();
  return g_object_new (BIBLE_TYPE_IMPORT_EXPORT,
                       "application", app,
                       NULL);
}

BibleImportExport *
bible_import_export_new_by_import (AdwApplication *app, const gchar *path)
{
  BibleImportExport *self = g_object_new (BIBLE_TYPE_IMPORT_EXPORT,
                                          "application", app,
                                          NULL);
  bible_import_export_set_path (self, path);

#ifdef DEBUG
  g_print ("Arquivo ZIP selecionado para importação: %s\n", path);
#endif

  bible_import_export_open_preload_import (self);

  return self;
}

BibleImportExport *
bible_import_export_new_by_export (AdwApplication *app, const gchar *path)
{
  BibleImportExport *self = g_object_new (BIBLE_TYPE_IMPORT_EXPORT,
                                          "application", app,
                                          NULL);
  bible_import_export_set_path (self, path);

#ifdef DEBUG
  g_print ("Arquivo ZIP selecionado para exportação: %s\n", path);
#endif

  bible_import_export_open_preload_export (self);

  return self;
}

/* =========================================================================
 * FUNÇÕES UTILITÁRIAS (Para você controlar a interface durante a importação)
 * ========================================================================= */

/**
 * bible_import_export_set_loading:
 * @self: A instância da janela
 * @loading: TRUE para bloquear a tela com o Spinner, FALSE para liberar
 */
void
bible_import_export_set_loading (BibleImportExport *self, gboolean loading)
{
  g_return_if_fail (BIBLE_IS_IMPORT_EXPORT (self));

  /* Controla o Spinner */
  gtk_widget_set_visible (GTK_WIDGET (self->loading_spinner), loading);
  gtk_spinner_set_spinning (self->loading_spinner, loading);

  /* Controla a Barra de Progresso colada no topo */
  gtk_widget_set_visible (GTK_WIDGET (self->progress_bar), loading);
  if (!loading) {
    gtk_progress_bar_set_fraction (self->progress_bar, 0.0);
  }

  /* Desativa a interação com a navegação de páginas enquanto carrega */
  gtk_widget_set_sensitive (GTK_WIDGET (self->view_stack), !loading);
}

/**
 * bible_import_export_update_progress:
 * @self: A instância da janela
 * @fraction: Valor de 0.0 a 1.0 indicando o progresso
 */
void
bible_import_export_update_progress (BibleImportExport *self, double fraction)
{
  g_return_if_fail (BIBLE_IS_IMPORT_EXPORT (self));

  gtk_widget_set_visible (GTK_WIDGET (self->progress_bar), TRUE);

  gtk_progress_bar_set_fraction (self->progress_bar, fraction);
}

/**
 * bible_import_export_show_notification:
 * @self: A instância da janela
 * @message: Mensagem a ser exibida no banner
 */
void
bible_import_export_show_notification (BibleImportExport *self, const char *message)
{
  g_return_if_fail (BIBLE_IS_IMPORT_EXPORT (self));

  adw_banner_set_title (self->notification_banner, message);
  adw_banner_set_revealed (self->notification_banner, TRUE);
}

void
bible_import_export_set_path (BibleImportExport *self, const gchar *path)
{
  self->path = g_strdup(path);
}

static void
bible_import_export_open_preload_import (BibleImportExport *self)
{
  GListStore *store_table;
  GError *error = NULL;

  adw_view_stack_set_visible_child_name (self->view_stack, "import");

  store_table = tools_ie_backup_preload_import (self->path, &error);

  if (error!=NULL){
    g_warning ("WARNING: %s", error->message);
  }else{
    self->selection_model = gtk_no_selection_new (G_LIST_MODEL (store_table));
    gtk_column_view_set_model (GTK_COLUMN_VIEW (self->table_models), GTK_SELECTION_MODEL (self->selection_model));

    gtk_column_view_set_single_click_activate (GTK_COLUMN_VIEW (self->table_models), TRUE);
    g_signal_connect (self->table_models, "activate", G_CALLBACK (on_item_activated_cb), self);
  }
}

static void
bible_import_export_open_preload_export (BibleImportExport *self)
{
  GListStore *store_table;
  GError *error = NULL;

  adw_view_stack_set_visible_child_name (self->view_stack, "export");

  store_table = tools_ie_backup_preload_export (self->path, &error);

  if (error!=NULL){
    g_warning ("WARNING: %s", error->message);
  }else{
    self->export_selection_model = gtk_no_selection_new (G_LIST_MODEL (store_table));
    gtk_column_view_set_model (GTK_COLUMN_VIEW (self->export_table_models), GTK_SELECTION_MODEL (self->export_selection_model));
  }

}

static void
on_import_btn_start_clicked (GtkButton *btn, gpointer user_data)
{
  BibleImportExport *self = BIBLE_IMPORT_EXPORT (user_data);
  GError *error = NULL;

  tools_ie_backup_import_by_story (G_LIST_STORE (gtk_no_selection_get_model (self->selection_model)),
                                   self->path,
                                   self,
                                   tools_context_get_default (),
                                   &error );
}

static void
on_export_btn_start_clicked (GtkButton *btn, gpointer user_data)
{
  BibleImportExport *self = BIBLE_IMPORT_EXPORT (user_data);
  GError *error = NULL;

  tools_ie_backup_export_by_story (G_LIST_STORE (gtk_no_selection_get_model (self->export_selection_model)),
                                   self->path,
                                   self,
                                   tools_context_get_default (),
                                   &error );
}

// 1. O CALLBACK SETUP: Cria o widget visual quando a linha é inicializada
static void
on_selecionar_setup (GtkSignalListItemFactory *factory, GtkListItem *list_item, gpointer user_data)
{
  GtkWidget *check = gtk_check_button_new ();
  gtk_widget_set_halign (check, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (check, GTK_ALIGN_CENTER);

  // Define o CheckButton como o filho visual deste item da lista
  gtk_list_item_set_child (list_item, check);
}

// 2. O CALLBACK BIND: Vincula o dado da memória ao widget de forma bidirecional
static void
on_selecionar_bind (GtkSignalListItemFactory *factory, GtkListItem *list_item, gpointer user_data)
{
  GtkWidget *check = gtk_list_item_get_child (list_item);

  // Criamos um bind bidirecional real usando o GObject
  // G_BINDING_SYNC_CREATE garante que o estado atual do dado seja copiado para a tela imediatamente
  GBinding *binding = g_object_bind_property (gtk_list_item_get_item (list_item), "selecionar",
                                              check, "active",
                                              G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);

  // Armazenamos a referência do bind no list_item para podermos limpar no unbind se necessário
  g_object_set_data (G_OBJECT(list_item), "meu-binding", binding);
}

// 3. O CALLBACK UNBIND: Executado quando a linha sai da tela (limpeza de memória)
static void
on_selecionar_unbind (GtkSignalListItemFactory *factory, GtkListItem *list_item, gpointer user_data)
{
  GBinding *binding = g_object_get_data (G_OBJECT (list_item), "meu-binding");
  if (binding) {
    g_binding_unbind (binding);
    g_object_set_data (G_OBJECT (list_item), "meu-binding", NULL);
  }
}

static void
on_import_file_selected (GObject      *source_object,
                         GAsyncResult *res,
                         gpointer      user_data)
{
  BibleImportExport *self = BIBLE_IMPORT_EXPORT (user_data);
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  GError *error = NULL;
  GFile *file = gtk_file_dialog_open_finish (dialog, res, &error);

  if (file != NULL) {
    gchar *path = g_file_get_path (file);

    bible_import_export_set_path (self, path);
    bible_import_export_open_preload_import (self);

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
on_btn_go_import_clicked (BibleImportExport *self, GtkButton *button)
{
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  GtkFileFilter *filter, *filterdef;
  GListStore *filters;
  gtk_file_dialog_set_title (dialog, _("Select BackUP file (.zip) or (.bible)"));

  /* Cria um filtro para exibir apenas arquivos .zip */
  filter = gtk_file_filter_new ();
  gtk_file_filter_set_name (filter, _("ZIP files (*.zip)"));
  gtk_file_filter_add_suffix (filter, "zip");

  /* Cria um filtro para exibir apenas arquivos .bible, Crie essa nova extensão,
   * ainda preciso declarar ela, para que o usuario consiga compartilhar com
   * mais facilidades ... */
  filterdef = gtk_file_filter_new ();
  gtk_file_filter_set_name (filterdef, _("BIBLE files (*.bible)"));
  gtk_file_filter_add_suffix (filterdef, "bible");

  filters = g_list_store_new (GTK_TYPE_FILE_FILTER);
  g_list_store_append (filters, filter);
  g_list_store_append (filters, filterdef);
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

static void
on_export_file_selected (GObject      *source_object,
                         GAsyncResult *res,
                         gpointer      user_data)
{
  BibleImportExport *self = BIBLE_IMPORT_EXPORT (user_data);
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  GError *error = NULL;
  GFile *file = gtk_file_dialog_save_finish (dialog, res, &error);

  if (file != NULL) {
    gchar *path = g_file_get_path (file);

    bible_import_export_set_path (self, path);
    bible_import_export_open_preload_export (self);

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
on_btn_go_export_clicked (BibleImportExport *self, GtkButton *button)
{
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  gtk_file_dialog_set_title (dialog, _("Export BackUP"));
  gtk_file_dialog_set_initial_name (dialog, _("HolyBible.zip"));

  /* Abre o diálogo em modo de salvamento */
  gtk_file_dialog_save (dialog,
                        GTK_WINDOW (gtk_widget_get_root (GTK_WIDGET (self))),
                        NULL,
                        on_export_file_selected,
                        self);

  g_object_unref (dialog);
}

static void
on_item_activated_cb (GtkColumnView *column_view,
                      guint          position,
                      gpointer       user_data)
{
  BibleImportExport *self = BIBLE_IMPORT_EXPORT (user_data);

  // Obtém o modelo atual da tabela
  GtkSelectionModel *sel_model = gtk_column_view_get_model (column_view);

  // Como você usou GtkNoSelection, o modelo interno é o seu 'store_table'
  GListModel *list_model = G_LIST_MODEL (sel_model);

  // Resgata o objeto/ponteiro específico da linha que foi clicada
  gpointer item = g_list_model_get_item (list_model, position);

  if (item != NULL) {
    tools_ie_backup_import_onclick_item (item, self);
    g_object_unref (item);
  }
}

void
bible_import_export_nav_import_push_by_tag (BibleImportExport *self, const gchar *tag)
{
  g_return_if_fail (self!=NULL);

  adw_navigation_view_push_by_tag (self->nav_view_import, tag);
}

void
bible_import_export_page_form_zefania_set_data (BibleImportExport *self, GObject *data)
{
  bible_import_form_zefania_set_data (self->import_page_form_zefania, data);
}
