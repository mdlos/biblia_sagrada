# Holy Bible App - Data Translation Guide

This guide explains how to use the **Holy Bible App**'s i18n system to handle translations—covering the graphical user interface and books, as well as external components such as audiobooks, (e.g., Quiz - Module)..

---

## 1. The Graphical User Interface

The application uses 'glib' and 'gtk-4.0' i18n and l10n functions to handle translation; we recommend that the translator follow the file provided by the developer as a guide:

- uses the .po file format
- Copy the file and name it after the 'locale' you wish to make available. [Base C - Translation](../../po/c.po)

---

## 2. Audiobook

All files are stored in the user's local folder; this depends on the operating system. If you'd like to know, we use the following command: "`g_get_user_data_dir()`"

- `C:\Users\<name-user>\AppData\Local` **(Windows)**
- `~/.local/share` **(Linux/MacOS)**
- `~/.var/app/org.temple.Bible` **(Flatpak)**
- `/data/user/0/org.temple.Bible/.local/share` **(Android)**

```text
.<local-user-data>/bible/
├── audiobook/               # Media repository folder
│   └── pt_BR/               # Language/Locale code
│       └── 1/               # Book Nr (e.g., 1 for Genesis)
│           ├── Genesis 01.mp3
│           └── ...
```

---

## 3. Module Books

To do this, you need to set up a CSV import for the following 'Models'; for more information, follow the guide: **[Import/Export Documentation](../import_export/README.md)**

| Models Name | Module | Description |
| :--- | :--- | :--- |
| **`Version`** | Bible | Stores metadata for different translations and Bible versions (e.g., KJV, WEB). |
| **`Book`** | Bible | Contains information about the books of the Bible (names, testaments, division). |
| **`Refs`** | Bible | Mapping table for cross-references between different verses and passages. |
| **`Verse`** | Bible | Stores the actual text of every verse linked to its respective book and chapter. |

### 3.1 Models Version

Follow the CSV file standards; the delimiter used is <kbd>,</kbd>.


| id | locale | version | code | oars |
| :--- | :--- | :--- | :--- | :--- |
| Identificator (integer) | Locale system (String) | Version Name (String) | Code (String) | Age at which access to the content is permitted based on OARS (Integer) |


---

## 4. Module Annotations

The notes module requires two **"Models"**: Authors and notes.

| Models | Module | Description |
| :--- | :--- | :--- |
| **`AuthorNote`** | Bible | Formal theological commentaries, historical references, and authors' annotations. |
| **`Note`** | Bible | Personal user reflections, study insights from friends, and notes for future meditation. |

### 4.1 Models AuthorNote

Follow the CSV file standards; the delimiter used is <kbd>,</kbd>.

---

## 5. Module Quiz

There is some important information regarding the **'Quiz'** module: we use the `<local-user-data>/bible/static/` folder to index the icons from the database.

- If you would like to contribute more or download what has been done: **[QUIZ - DATAS](https://gitlab.com/teofanesp12/bible/-/tree/packages/datas/quiz)**

| Models | Module | Description |
| :--- | :--- | :--- |
| **`Medal`** | Quiz | Tracks gamification data, user achievements, score history, and unlocked medals. |
| **`Question`** | Quiz | Stores trivial or deep-study questions used across custom biblical quiz modules. |
| **`Option`** | Quiz | Contains multiple-choice answers mapped to each question, identifying the correct one. |

### 5.1 Models Medal

Follow the CSV file standards; the delimiter used is <kbd>,</kbd>.

