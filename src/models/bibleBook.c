/* bibleBook.c
 *
 * Copyright 2026 https://gitlab.com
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
#include "config.h"

#include <glib.h>
#include <gorm/models.h>

#include "bibleBook.h"
#include "bibleRefs.h"

struct _Book {
  GOrmModels parent_instance;

  guint id;
  gchar *locale;
  guint bNumber; /* Book Number */
  gchar *bName;  /* Book Name */
  gchar *bsName; /* Book Abbr */
};

G_DEFINE_FINAL_TYPE (Book, bible_book, G_ORM_TYPE_MODELS)

enum
{
  PROP_NONE,
  PROP_MODELS_ID,
  PROP_MODELS_LOCALE,
  PROP_MODELS_B_NUMBER,
  PROP_MODELS_B_NAME,
  PROP_MODELS_BS_NAME,
};

static void
bible_book_get_property  (GObject    *object,
                          guint       prop_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
  Book *self = BIBLE_BOOK (object);

  switch (prop_id)
    {
    case PROP_MODELS_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_MODELS_LOCALE:
      g_value_set_string (value, self->locale);
      break;
    case PROP_MODELS_B_NUMBER:
      g_value_set_uint (value, self->bNumber);
      break;
    case PROP_MODELS_B_NAME:
      g_value_set_string (value, self->bName);
      break;
    case PROP_MODELS_BS_NAME:
      g_value_set_string (value, self->bsName);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_book_set_property  (GObject      *object,
                          guint         prop_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  Book *self = BIBLE_BOOK (object);

  switch (prop_id)
    {
    case PROP_MODELS_ID:
      bible_book_set_id (self, g_value_get_uint (value));
      break;
    case PROP_MODELS_LOCALE:
      bible_book_set_locale (self, g_value_get_string (value));
      break;
    case PROP_MODELS_B_NUMBER:
      bible_book_set_bNumber (self, g_value_get_uint (value));
      break;
    case PROP_MODELS_B_NAME:
      bible_book_set_bName (self, g_value_get_string (value));
      break;
    case PROP_MODELS_BS_NAME:
      bible_book_set_bsName (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_book_finalize (GObject *object)
{
  Book *self = BIBLE_BOOK (object);

  g_free (self->locale);
  g_free (self->bName);
  g_free (self->bsName);

  G_OBJECT_CLASS (bible_book_parent_class)->finalize (object);
}

static void
bible_book_class_init (BookClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *glass = G_ORM_MODELS_CLASS (klass);

  glass->_meta = g_orm_meta_new ();
  g_orm_meta_set_table_name (glass->_meta, "bibleRef");

  object_class->get_property = bible_book_get_property;
  object_class->set_property = bible_book_set_property;
  object_class->finalize = bible_book_finalize;

  /**
   * Book:id:
   */
  g_object_class_install_property (object_class, PROP_MODELS_ID,
    g_param_spec_uint ("id", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * Book:locale:
   *
   * The locale for the model.
   *
   * Since: 0.01
   */
  g_object_class_install_property (object_class, PROP_MODELS_LOCALE,
    g_param_spec_string ("locale", NULL, NULL,
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
  /**
   * Book:bName:
   */
  g_object_class_install_property (object_class, PROP_MODELS_B_NAME,
    g_param_spec_string ("bName", NULL, NULL,
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
  /**
   * Book:bNumber:
   * Note: Alterado para g_param_spec_uint para bater com o tipo guint da struct
   */
  g_object_class_install_property (object_class, PROP_MODELS_B_NUMBER,
    g_param_spec_uint ("bNumber", NULL, NULL,
                       0, G_MAXUINT, 1,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
  /**
   * Book:bsName:
   */
  g_object_class_install_property (object_class, PROP_MODELS_BS_NAME,
    g_param_spec_string ("bsName", NULL, NULL,
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
}

static void
bible_book_init (Book *self){
  self->locale = NULL;
  self->bName = NULL;
  self->bsName = NULL;

  g_orm_models_set_pk (G_ORM_MODELS(self), "id");
  g_orm_models_set_table_name (G_ORM_MODELS(self), "bibleRef");
}

Book*
bible_book_new (void){
  Book* ref = g_object_new (BIBLE_TYPE_BOOK,
                         "model-pk", "id",
                         "table-name", "bibleRef",
                         NULL);
  return ref;
}

Book*
bible_book_new_with_search (guint bNumber,
                            const gchar *locale,
                            GOrmContext *context, GError **error)
{
  g_autoptr(GOrmQuery) query = g_orm_query_new ();

  GValue locale_value = G_VALUE_INIT;
  GValue bNumber_value  = G_VALUE_INIT;

  GPtrArray *books;

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, locale );
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);


  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int (&bNumber_value, bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_orm_query_set_limit (query, 1);

  books = g_orm_models_filter (BIBLE_TYPE_BOOK, query, error, context);

  g_value_unset(&locale_value);
  g_value_unset(&bNumber_value);

  if (books->len < 1){
    return NULL;
  }

  return BIBLE_BOOK(g_ptr_array_index (books, 0));
}

guint
bible_book_get_id (Book *ref)
{
  g_return_val_if_fail (BIBLE_IS_BOOK (ref), 0);
  return ref->id;
}

void
bible_book_set_id (Book *ref, guint id)
{
  g_return_if_fail (BIBLE_IS_BOOK (ref));

  if (ref->id != id) {
    ref->id = id;
    g_object_notify (G_OBJECT (ref), "id");
  }
}

gchar *
bible_book_get_locale (Book *ref)
{
  g_return_val_if_fail (BIBLE_IS_BOOK (ref), NULL);
  return ref->locale;
}

void
bible_book_set_locale (Book *ref, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_BOOK (ref));

  if (g_strcmp0 (ref->locale, locale) != 0) {
    g_free (ref->locale);
    ref->locale = g_strdup (locale);
    g_object_notify (G_OBJECT (ref), "locale");
  }
}

guint
bible_book_get_bNumber (Book *ref)
{
  g_return_val_if_fail (BIBLE_IS_BOOK (ref), 0);
  return ref->bNumber;
}

void
bible_book_set_bNumber (Book *ref, guint bNumber)
{
  g_return_if_fail (BIBLE_IS_BOOK (ref));

  if (ref->bNumber != bNumber) {
    ref->bNumber = bNumber;
    g_object_notify (G_OBJECT (ref), "bNumber");
  }
}

gchar *
bible_book_get_bName (Book *ref)
{
  g_return_val_if_fail (BIBLE_IS_BOOK (ref), NULL);
  return ref->bName;
}

void
bible_book_set_bName (Book *ref, const gchar *bName)
{
  g_return_if_fail (BIBLE_IS_BOOK (ref));

  if (g_strcmp0 (ref->bName, bName) != 0) {
    g_free (ref->bName);
    ref->bName = g_strdup (bName);
    g_object_notify (G_OBJECT (ref), "bName");
  }
}

gchar *
bible_book_get_bsName (Book *ref)
{
  g_return_val_if_fail (BIBLE_IS_BOOK (ref), NULL);
  return ref->bsName;
}

void
bible_book_set_bsName (Book *ref, const gchar *bsName)
{
  g_return_if_fail (BIBLE_IS_BOOK (ref));

  if (g_strcmp0 (ref->bsName, bsName) != 0) {
    g_free (ref->bsName);
    ref->bsName = g_strdup (bsName);
    g_object_notify (G_OBJECT (ref), "bsName");
  }
}

guint64
bible_book_get_cCount (Book *book, GError **error, GOrmContext *context){
  GOrmQuery *query = g_orm_query_new ();
  guint64 len;

  GValue bNumber_value = G_VALUE_INIT;

  g_return_val_if_fail (BIBLE_IS_BOOK (book), 0);

  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int(&bNumber_value, book->bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  len = g_orm_models_filter__len (BIBLE_TYPE_REFS, query, error, context);
  g_value_unset(&bNumber_value);

  return len;
}

/* GUI Functions */

const char *ui_factory_grid_template =
    "<interface>"
    "  <template class='GtkListItem'>"
    "    <property name='child'>"
    "      <object class='GtkBox'>"
    "        <property name='orientation'>vertical</property>"
    "        <property name='spacing'>6</property>"
    "        <property name='margin-top'>12</property>"
    "        <property name='margin-bottom'>12</property>"
    "        <property name='margin-start'>12</property>"
    "        <property name='margin-end'>12</property>"
    "        <child>"
    "          <object class='GtkImage'>"
    "            <property name='pixel-size'>48</property>"
    "            <property name='icon-name'>accessories-dictionary-symbolic</property>"
    "          </object>"
    "        </child>"
    "        <child>"
    "          <object class='GtkLabel'>"
    "            <property name='justify'>center</property>"
    "            <property name='max-width-chars'>25</property>"
    "            <property name='ellipsize'>end</property>"
    "            <binding name='label'>"
    "              <lookup name='bName' type='Book'>"
    "                <lookup name='item'>GtkListItem</lookup>"
    "              </lookup>"
    "            </binding>"
    "          </object>"
    "        </child>"
    "      </object>"
    "    </property>"
    "  </template>"
    "</interface>";

const char *ui_factory_list_template =
    "<interface>"
    "  <template class='GtkListItem'>"
    "    <property name='child'>"
    "      <object class='GtkBox'>"
    "        <property name='orientation'>horizontal</property>"
    "        <property name='spacing'>6</property>"
    "        <property name='margin-top'>6</property>"
    "        <property name='margin-bottom'>6</property>"
    "        <property name='margin-start'>50</property>"
    "        <property name='margin-end'>0</property>"
    "        <child>"
    "          <object class='GtkImage'>"
    "            <property name='pixel-size'>24</property>"
    "            <property name='icon-name'>accessories-dictionary-symbolic</property>"
    "          </object>"
    "        </child>"
    "        <child>"
    "          <object class='GtkLabel'>"
    "            <property name='xalign'>0</property>"
    "            <binding name='label'>"
    "              <lookup name='bName' type='Book'>"
    "                <lookup name='item'>GtkListItem</lookup>"
    "              </lookup>"
    "            </binding>"
    "          </object>"
    "        </child>"
    "      </object>"
    "    </property>"
    "  </template>"
    "</interface>";

GtkListItemFactory*
bible_book_list_get_factory (const gchar *search_view)
{
  GtkListItemFactory* factory;

  GBytes *bytes;

  if (g_strcmp0 (search_view, "grid")==0){
    bytes = g_bytes_new_static(ui_factory_grid_template, strlen(ui_factory_grid_template));
  }else if (g_strcmp0 (search_view, "list")==0){
    bytes = g_bytes_new_static(ui_factory_list_template, strlen(ui_factory_list_template));
  }else
    bytes = g_bytes_new_static(ui_factory_grid_template, strlen(ui_factory_grid_template));

  factory = gtk_builder_list_item_factory_new_from_bytes (NULL, bytes);
  g_bytes_unref(bytes);

  return factory;
}

GListStore*
bible_book_get_objects (GPtrArray *refs)
{
  GListStore *list_books = g_list_store_new(BIBLE_TYPE_BOOK);

  for (guint i=0;i < refs->len;i++){
    g_list_store_append (list_books, BIBLE_BOOK(g_ptr_array_index (refs, i)));
  }

  return list_books;
}
