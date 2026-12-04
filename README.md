# MD Boss

[![Latest release](https://img.shields.io/github/v/release/Flinterpop/MDBoss?sort=semver)](https://github.com/Flinterpop/MDBoss/releases/latest)
[![Release date](https://img.shields.io/github/release-date/Flinterpop/MDBoss)](https://github.com/Flinterpop/MDBoss/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/Flinterpop/MDBoss/total)](https://github.com/Flinterpop/MDBoss/releases)
[![License: MIT](https://img.shields.io/github/license/Flinterpop/MDBoss)](LICENSE)

*Last updated: 4 Dec 2026*

> **MD Boss is retired (4 Dec 2026).** There will be no further releases, fixes or support. The last release still works and stays available on the [releases page](https://github.com/Flinterpop/MDBoss/releases), and the source stays here under the MIT licence for anyone who wants to carry it on. **Help ▸ Check for updates** will keep reporting that you are up to date. Everything below describes the app as it was at its last release.

A local Markdown manager, editor, and GitHub-style viewer for Windows.

MD Boss browses Markdown files across up to **five root folders**, edits them
in a source pane, and renders a **live preview** using the **GitHub-light**
theme. Rendering is **100% offline** — mermaid, KaTeX, the GitHub stylesheet,
and syntax highlighting are all bundled — and the preview web view is
**network-locked** so document content can never reach the network.

It ships as a native **C++ / wxWidgets** build. (A Python/PySide6 version of
the same app lives in the repo but is **deprecated** — see
[The Python app (deprecated)](#the-python-app-deprecated) below.)

## Screenshot
<img width="2510" height="1628" alt="image" src="https://github.com/user-attachments/assets/720d7dd5-5ae2-474c-8fe0-a85dc809b7cd" />


## Features

**Preview style**
- **Two looks, switchable from the View menu and remembered:** **GitHub** (the default — GitHub's own stylesheet, ruled headings, GitHub syntax colours) and **Notes** (quieter and more page-like: Segoe UI, unruled headings, tighter rhythm, code in a rounded bordered panel with an Xcode-style palette). Only the styling changes; switching re-renders in place, and PDF export uses whichever style is showing.

**Export**
- **Export as PDF** (File menu) — the document exactly as the preview renders it: GitHub styling, code-block shading and syntax colours, mermaid, KaTeX, tables and task-list boxes. **Hyperlinks are blue and clickable**, written as real PDF link annotations, and no browser header/footer is stamped on the pages.

**Lists**
- **Four standing lists**, kept as ordinary Markdown in an `MD_Internal` folder beside your `MD_Inbox` and reachable from the **Lists** menu: **login records** (a table of Name / Link / Login / PW / Last Changed / Notes in `logins.md`), **to-dos** (`Ctrl+T`, a dated tickable checklist in `ToDoList.md`), **Grail Diary entries** (free Markdown under a dated heading in `GrailDiary.md`), and **fact records** (a searchable index of dated facts — Date / Fact / Tags / Source in `Facts.md`, where the date is the date the fact is true of, not the day it was typed). Entries are appended, never rewritten, so the files stay perfectly editable by hand — and they appear in the files tree, the counts and the Contents search like any other document.
- **Tech-note index:** **Lists ▸ Tech Notes ▸ Show the list** finds every document whose front matter carries both a `GUID` and `TechNote` in its `keywords` — the two the TechNote template writes — and generates `MD_Internal\TechNotes.md`, a table of TN index, title, version, subject, GUID and file. **Each title is a link — click one to open that note.** **Refresh the list** (`Ctrl+Shift+R`) rebuilds it where it stands, keeping your place if you are reading it. Derived from the documents each time rather than accumulated, so notes made outside MD Boss, renamed, moved or deleted all come out right. New notes are **numbered `2026.04`** — the year and a sequence that restarts each January, taken one past the highest already in use; a number two notes both claim is reported under the table. An existing document becomes one with **Update as TechNote** from the tree's right-click menu, which adds only what is missing and numbers it in the document's own year where its front matter names one.
- `logins.md` stores passwords **in plain text**, so MD Boss writes a `.gitignore` into `MD_Internal` when it creates the folder — the files cannot be committed to a repository by accident. Anyone who can read the folder can read the passwords, and the Contents search indexes them.

**Browse & manage**
- Up to five root folders in one combined file tree; each folder shows its recursive Markdown-file count, and folders holding no Markdown are hidden. **A single click opens a file, and the arrow keys browse** — move the selection and that document is shown, so you can walk a folder and read each file as you pass it. Browsing deliberately does not fill up **Recent** and never interrupts you with a prompt; press **Enter** to open properly. The folders you leave open are remembered between runs. Filter box, and full right-click file management (new from template, new folder, rename, delete (to the Recycle Bin), reveal in File Explorer, copy path).
- **Back and Forward** (the **←** / **→** toolbar buttons, or **Alt+Left** / **Alt+Right**) walk the documents you have read — following everything you looked at, arrow-key browsing included. Each greys out when there is nowhere to go that way, a document deleted or moved since you saw it is skipped rather than stopping you, and opening something new drops the forward trail as a browser does.
- **Flat-list view:** right-click any folder — a root or a subfolder at any depth — and choose **Show as flat list** to see every Markdown file beneath it in one list instead of a folder tree — handy for a deep structure holding only a few documents. A flattened folder is marked `(flat)` after its count. Each folder is independent, so one subfolder can be flat while its siblings stay trees. The choice is remembered per folder.
- **Drag to move:** drag a document onto a folder in the tree to move it on disk (dropping onto a file puts it beside that file). Folders are not draggable. Moves are silent within a top-level folder and ask only when it matters — replacing an existing name, or crossing to a different root. A moved file keeps its place in Favorites and Recent, and if it is the open document MD Boss follows it, so Ctrl+S still saves where you expect. No undo: drag it back.
- **Skip folders when scanning:** right-click any folder inside a root and choose **Skip when scanning** to leave a build tree, a package cache or an application's output directory out of the walk — folders like these routinely hold hundreds of times more files than your documents do. A skipped folder is still listed, marked `(excluded)`, so you can find it and put it back. The scan itself runs in the background and the roots appear straight away; a root large enough to hit the safety limit is marked `(partial — scan limit reached)` rather than quietly showing a short list.
- **Filtering keeps the tree:** typing in the filter box prunes the tree rather than flattening it — folders with no surviving file drop out, the rest keep their place, and the tree opens itself down to every match, so a result shows you where the document lives. Clearing the box restores the shape you had.
- **Search inside files:** the filter box matches filenames as you type; tick **Contents** beside it to search the text inside every Markdown file under your roots as well. Each text match is listed with its line number and the matching line. Runs in the background so the window never freezes, and a search you type past is abandoned rather than finishing into a stale list.
- Recent documents at the top of the left pane: the last six you opened,
  newest-first, maintained automatically.
- Favorites below Recent (both resizable): newest-first, up to ten, with a
  right-click menu and export / import / clear.
- New-file templates (`%APPDATA%\MDBoss\templates`; `{{title}}`/`{{date}}`/`{{year}}`/`{{guid}}`/`{{tnindex}}` placeholders), including a **TechNote** starter that carries its banner logo inline so it renders before the document is saved, then drops `background-logo.png` beside the file and switches to the ordinary relative reference on the first save.
- Works as a plain Markdown viewer too: **Ctrl+O**, drag-and-drop, or a path on
  the command line opens any file on disk, root folder or not. A second launch
  hands its document to the running window instead of starting another copy.
  A document from outside your root folders shows its **full path** in the title
  bar, so you always know which copy is open, and **Ctrl+W** (or the toolbar
  **×**) closes it again without closing the window.
- **Snippets menu:** the five GitHub alert callouts (Note, Tip, Important,
  Warning, Caution), a Mermaid diagram fence, a GFM table, and **Insert image
  file…** which browses for an image and writes a reference relative to the
  document. Every snippet is spaced so it renders as a block rather than as
  literal text, and the preview renders them the way GitHub does.
- Saving a never-saved document suggests a filename from its title (YAML
  `title:`, else the first heading), sanitised for Windows.
- Pane visibility and the Hide-YAML choice are written the moment you change
  them, so the layout survives however the app ends.
- Registers as a Windows Markdown handler (per-user, no admin) from the
  **File types…** dialog or an installer checkbox — Windows still requires you
  to pick the default yourself, which the dialog walks you through.
- `MD_Inbox`: create a folder of that name in a root and use **Import files
  into MD_Inbox…** to copy documents in, collision-safe.

**Edit & preview**
- Source editor with line numbers beside a live GitHub-rendered preview,
  synced scrolling in both directions, and a document outline that jumps the
  preview to a heading.
- Optional hiding of a leading YAML front-matter block; the document name and
  app version show in the title bar.

**Rendering** (all offline)
- Mermaid diagrams, embedded images, raw HTML embeds (sanitized).
- GitHub alerts (`> [!NOTE]` …) and MkDocs/Material admonitions
  (`!!!` / `???` / `???+`).
- LaTeX math (`$…$`, `$$…$$`) via KaTeX; syntax-highlighted code
  (highlight.js).
- **Bare URLs are links**, as on GitHub — `http://`, `https://`, `www.` and
  `user@host`, **including addresses with a port** like
  `https://10.10.10.88:8443/admin`. A URL in a code span or fence stays
  literal, and only `http`/`https` are ever made clickable.
- **Links between your own documents open in MD Boss.** A link to another
  Markdown file opens it here rather than in a browser; a link to any other
  kind of file does nothing, because following one would mean launching it.
  Web links still open in your browser, and the preview itself never fetches
  a remote byte.

**Distribution**
- Windows installer + portable zip. **In-app auto-update** downloads and
  installs new releases in place.
- Remembers your roots, window layout, recent documents, favorites, and
  preferences.

## Install

Download **MDBoss-Cpp-Setup.exe** or **MDBoss-Cpp-Portable.zip** from the
[Releases](https://github.com/Flinterpop/MDBoss/releases/latest) page. The
installer installs for all users, into Program Files, and asks for
administrator rights to do so. The portable zip holds an `MDBoss` folder —
extract it somewhere and run `MDBoss.exe` from inside it.

> **Installed just for yourself by an earlier build?** The next install or
> update moves MD Boss to Program Files and removes the per-user copy, keeping
> it as the Markdown handler if it was one. Your settings in `%APPDATA%\MDBoss`
> are untouched.

> **Upgrading from v1.8.0 or earlier?** Those builds installed into
> `Program Files (x86)` — the installer was running in 32-bit mode even though
> the app is 64-bit. Installing v1.9.0 or later **moves** the existing copy to
> `Program Files` rather than leaving two behind. Your settings live in
> `%APPDATA%\MDBoss` and are untouched. An empty
> `Program Files (x86)\MD Boss Cpp` folder may be left over; it holds nothing
> and can be deleted.

It updates itself from `Help → Check for updates`: an installed copy
downloads `MDBoss-Cpp-Setup.exe`, a portable copy (no uninstaller beside the
exe) downloads `MDBoss-Cpp-Portable.zip` and swaps itself in place; either
way it waits for the app to close, updates, and reopens. An installed copy's
update shows the Windows administrator prompt; declining it leaves the current
version in place and reopens it.

> **Running an old Python build (Windows or the Linux AppImage)?** It is no
> longer maintained, and releases no longer carry `MDBoss-Setup.exe`,
> `MDBoss-Portable-App.zip` or `MDBoss-x86_64.AppImage`, so it will not
> update itself past v1.2.1 — install `MDBoss-Cpp-Setup.exe` from here
> instead, then uninstall *MD Boss* (the Python one) if you no longer want
> it. Both read the same settings file, so your roots, favorites and recents
> carry over. Linux is no longer supported.

## Build from source

```
cmake -S MDBossCpp -B MDBossCpp/build
cmake --build MDBossCpp/build --config Release
ctest --test-dir MDBossCpp/build -C Release
```

Needs vcpkg at `C:\vcpkg` (triplet `x64-windows-static`), installed **without**
the `webview` feature — the preview is a WebView2 this app creates and owns,
because `wxWebView`'s Edge backend never delivers `WebResourceRequested` and so
cannot enforce the network lock. The installer is about 5 MB and needs no VC++
redistributable.

It reads and writes `%APPDATA%\MDBoss\config.json`, keeping its window layout
under `wx_*` keys, so it shares one profile with the old Python app without
the two fighting over settings.

## Build a release

```
.\release.ps1 <version>       # e.g. .\release.ps1 1.2.2
```

This bumps the version **everywhere it appears** (seven files, listed in the
script), builds the installer and portable zip (Inno Setup 6), runs the
`ctest` suite, commits and pushes, then publishes a GitHub release with both
assets. Requires CMake with a Visual Studio toolchain and vcpkg, Inno Setup 6,
`gh` (authenticated) and `git`. Installed copies then pick up the new release
via the in-app updater.

Bump the version by hand and you will miss a file; that is what the script and
the lockstep test exist to prevent.

## The Python app (deprecated)

`app.py` + `mdrender.py` are a Python/PySide6 build of the same application.
It was the original implementation and the reference the C++ app was ported
against; **as of v1.2.2 it is deprecated.** It is kept in the repo for
reference only — it is no longer built, released, or supported, and the Linux
AppImage that was built from it is discontinued. The C++ app in `MDBossCpp/`
is now the reference implementation.

You can still run it from source:

```
pip install -r requirements.txt
python app.py
```

`CLAUDE.md` records the conventions and the traps that produced them, and
which behaviours of the C++ app deliberately differ from this legacy one.

## License

MIT — see [LICENSE](LICENSE).
