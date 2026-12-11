/* models.h
 *
 * Copyright 2024 Teofanes Paz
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
#include <glib.h>
#include <glib-object.h>

#include "database.h"
#include "query.h"
#include "context.h"
#include "meta.h"

G_BEGIN_DECLS

#define G_ORM_TYPE_MODELS                                  (g_orm_models_get_type ())

typedef struct _GOrmModelsPrivate                           GOrmModelsPrivate;
typedef struct _GOrmModelsClass                             GOrmModelsClass;
typedef struct _GOrmModels                                  GOrmModels;

G_DECLARE_DERIVABLE_TYPE (GOrmModels, g_orm_models, G_ORM, MODELS, GObject)
/*
struct _GOrmModels
{
  /< private >/
  GObject parent_instance;

  GOrmModelsPrivate *priv;
};*/

struct _GOrmModelsClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  /* signals */
  void                      (* update)              (GOrmModels        *models);
  void                      (* startup)             (GOrmModels        *models);

  /* func */
  void                      (* save)                (GOrmModels        *models, GOrmContext *context);
  void                      (* read)                (GOrmModels        *models, GOrmContext *context);
  void                      (* del)                 (GOrmModels        *models, GOrmContext *context);
  GPtrArray*                (* filter)              (GOrmModels        *models,
                                                     GOrmQuery         *query, GOrmContext *context);

  void                      (* order)                (GOrmModels       *models,
                                                      const gchar      *order_by);

  // TABLE FUNC
  void                      (* create)                (GOrmModels        *models, GOrmContext *context);
  void                      (* destroy)               (GOrmModels        *models, GOrmContext *context);

  /*< private >*/
  GOrmMeta    *_meta;
  gpointer padding[7];
};

//GType       g_orm_models_get_type     (void) G_GNUC_CONST;


GType
g_orm_models_get_pk_type (GOrmModels *model);
const gchar *
g_orm_models_get_pk (GOrmModels *model);
void
g_orm_models_set_pk (GOrmModels *model,  const gchar *pk);
const gchar *
g_orm_models_get_table_name (GOrmModels *model);
void
g_orm_models_set_table_name (GOrmModels *models,  const gchar *table_name);
gchar*
g_orm_models__get_table_name (GType object_type);



void
g_orm_models_read (GOrmModels *models, GOrmContext *context);
void
g_orm_models_save   (GOrmModels *models, GOrmContext *context);
void
g_orm_models_delete (GOrmModels *models, GOrmContext *context);
void
g_orm_models_create (GOrmModels *models, GOrmContext *context);

GListStore*
g_orm_models_filter_get_store (GType object_type, GOrmQuery *query, GOrmContext *context, GError **error);
GPtrArray*
g_orm_models_filter (GType object_type, GOrmQuery *query, GError **error, GOrmContext *context);
GPtrArray*
g_orm_models_filter_with_database (GOrmDatabase *database, GType object_type, GOrmQuery *query, GError **error);
GPtrArray*
g_orm_models_filter_with_conn (GdaConnection *conn, GType object_type, GOrmQuery *query, GError **error);


gint64
g_orm_models_filter__len_with_conn (GdaConnection *conn,
                                    GType object_type, GOrmQuery *query,
                                    GError **error);
gint64
g_orm_models_filter__len_with_database (GOrmDatabase *database,
                                        GType object_type, GOrmQuery *query,
                                        GError **error);
guint64
g_orm_models_filter__len (GType object_type,
                          GOrmQuery *query, GError **error,
                          GOrmContext *context);

void
g_orm_models_delete_with_query (GType object_type, GOrmQuery *query, GError **error, GOrmContext *context);

void
g_orm_models_populate_with_data (GOrmModels *self,
                                 guint index,
                                 GdaDataModel *data,
                                 GError **error);
gpointer
g_orm_models_new_with_data (GType object_type, guint index, GdaDataModel *data);


GOrmModelsClass* g_orm_models_get_class (GType object_type);

//G_DEFINE_AUTOPTR_CLEANUP_FUNC(GOrmModels, g_object_unref)

/* Class Models */
const gchar*
g_orm_models_class_get_primary_key (GOrmModelsClass *klass);
void
g_orm_models_class_set_primary_key (GOrmModelsClass *klass, const gchar* pk);

void
g_orm_models_class_set_table_name (GOrmModelsClass *klass, const gchar* tb_name);

GOrmMeta *
g_orm_models_get_meta (GType object_type);

G_END_DECLS
