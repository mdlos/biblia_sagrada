# Holy Bible App - Data Backup Guide (Import & Export)

This guide explains how to use the backup system in the **Holy Bible App** to export your data or import external content, including audiobooks and application databases.

---

## 📂 Backup File Structure (.zip)

Whenever you generate or prepare a backup file (`.zip`) for the application, it **must** strictly adhere to the following directory tree structure. The application reads from specific relative paths to map audio tracks and database tables correctly.

```text
.
├── audiobook
│   └── pt_BR
│       ├── 1
│       │   ├── Gênesis 01.mp3
│       │   ├── Gênesis 02.mp3
│       │   └── Gênesis 03.mp3
│       ├── 2
│       ├── 3
│       ├── 4
│       ├── 5
│       ├── 7
│       ├── 8
│       └── 9
└── models
    ├── Medal.csv
    ├── Option.csv
    └── Question.csv
```

### Key Components:
* **`audiobook/`**: Contains language-specific audio subdirectories (e.g., `pt_BR`). Inside the language folder, audiobooks are cataloged by numerical book identifiers containing the respective `.mp3` tracks.
* **`models/`**: Contains the internal application structural data exported as tabular `.csv` configurations (such as Quiz Questions, Options, Medals, Bible Versions, and Verses).

---

## ⚙️ How to Access the Import/Export Features

The data management tools are located within the **Advanced Settings** menu of the application UI.

1. Open the **Holy Bible** application.
2. Click on the gear icon labeled **Advanced** in the bottom right corner of the navigation bar.
3. In the panel that appears, look for the **Import Data** and **Export Data** sections.

<!-- markdownlint-disable -->
<p align="center">
  <img src="./ie_gui.png" alt="Bible Advanced Settings" width="410" height="733"/>
</p>
<!-- markdownlint-enable -->

---

## 📤 Exporting Your Data

To save your current progress, downloaded audio tracks, and quiz records to an external backup package:

1. Locate the **Export Data** section under the Advanced settings panel.
2. Click on the green **Export** button next to **Export Settings**.
3. Choose a destination folder and filename on your device when prompted.
4. The system will bundle all localized database models and active `audiobook/` contents into a compressed `.zip` package conforming to the structure shown above.

---

## 📥 Importing External Data

To load an existing backup configuration or inject a structured dataset (e.g., new Bible versions or missing audiobook narratives):

1. Ensure your `.zip` archive exactly mirrors the structure specified in the [Backup File Structure](#-backup-file-structure-zip) section. Missing parent directories like `models/` or improperly mapped file extensions will cause the processor to skip entries.
2. Go to the **Import Data** section under the Advanced settings panel.
3. Click on the green **Import** button next to **Import Settings**.
4. Select the `.zip` backup package from your file storage explorer.
5. The application will securely process and clean the local staging cache, expand the assets to their native configuration pathways (`user_data_dir/bible/`), and update the internal database schemas seamlessly.

## 📌 Table of Contents

- [Backup Package Structure](#1-backup-package-structure)
- [Database Models Reference Table](#2-database-models-reference-table)
- [How to Use the Interface](#3-how-to-use-the-interface)

---

### 1. Backup Package Structure
The generated backup is a standard `.zip` file containing two main root folders: `models/` (for structured data) and `audiobook/` (for media files).

```text
.
├── audiobook/               # Media repository folder
│   └── pt_BR/               # Language/Locale code
│       └── 1/               # Book Nr (e.g., 1 for Genesis)
│           ├── Genesis 01.mp3
│           └── ...
└── models/                  # Database CSV files folder
    ├── Medal.csv
    ├── Option.csv
    └── ...
└── static/                  # STATIC Files Access
    ├── logo.png
    ├── img.svg
    └── ...
```

---

### 2. Database Models Reference Table

Below is the description of each generated file inside the `models/` and `audiobook/` directories, mapping them to their application functions:

| File / Folder Name | Module | Description |
| :--- | :--- | :--- |
| **`models/Version.csv`** | Bible | Stores metadata for different translations and Bible versions (e.g., KJV, WEB). |
| **`models/Book.csv`** | Bible | Contains information about the books of the Bible (names, testaments, division). |
| **`models/Refs.csv`** | Bible | Mapping table for cross-references between different verses and passages. |
| **`models/Verse.csv`** | Bible | Stores the actual text of every verse linked to its respective book and chapter. |
| **`models/Promises.csv`** | Bible | Highlighted verses filtered by specific thematic promises for devotional reading. |
| **`models/AuthorNote.csv`** | Bible | Formal theological commentaries, historical references, and authors' annotations. |
| **`models/Note.csv`** | Bible | Personal user reflections, study insights from friends, and notes for future meditation. |
| **`models/Medal.csv`** | Quiz | Tracks gamification data, user achievements, score history, and unlocked medals. |
| **`models/Question.csv`** | Quiz | Stores trivial or deep-study questions used across custom biblical quiz modules. |
| **`models/Option.csv`** | Quiz | Contains multiple-choice answers mapped to each question, identifying the correct one. |
| **`audiobook/`** | Audio | Dynamic directory structure mapping language codes and book IDs to `.mp3` narration tracks. |

---

### 3. How to Use the Interface
*(Keep your existing step-by-step instructions from your current file here)*

---

### 4. Recommendations

The recommendation for handling dates is to use the following format: `%Y-%m-%d`

