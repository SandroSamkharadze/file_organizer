# File Organizer

A small command-line C++ utility that organizes the regular files in a directory into category folders.

## Features

- **First-character sorting** (default): files are grouped into `A-Z`, `0-9`, or `Misc` folders.
- **Extension sorting**: add `--extsort` to group files by lowercase file extension, such as `jpg`, `pdf`, or `txt`.
- **Dry run by default**: preview directories and moves without changing the filesystem.
- **Collision protection**: existing names are preserved by appending a numbered suffix, for example `report (1).pdf`.
- **Safe directory handling**: subdirectories and other non-regular entries are ignored.
- **Extension-mode exclusions**: files without an extension are left untouched.

## Requirements

- A C++17-compatible compiler
- Standard C++ filesystem support

## Build

Compile the source with a C++17 compiler:

```bash
g++ -std=c++17 fileOrganizer.cpp -o file_organizer
```

## Usage

```bash
./file_organizer <directory> [--extsort] [--run]
```

The target directory is passed as the first argument. Both sorting options can be combined with `--run`.

### Preview first-character sorting

```bash
./file_organizer /path/to/directory
```

This dry run groups filenames beginning with letters under `A-Z` folders, names beginning with digits under `0-9`, and other names under `Misc`.

Example preview:

```text
=== DRY RUN MODE (add --run to execute moves) ===
[MKDIR] /path/to/directory/J
[MOVE]  journey.txt -> J/journey.txt
[MOVE]  2026-report.pdf -> 0-9/2026-report.pdf
[MOVE]  @notes.txt -> Misc/@notes.txt
```

### Execute first-character sorting

```bash
./file_organizer /path/to/directory --run
```

### Preview extension sorting

```bash
./file_organizer /path/to/directory --extsort
```

### Execute extension sorting

```bash
./file_organizer /path/to/directory --extsort --run
```

## Sorting Rules

### First character mode

- Alphabetic filenames are grouped by uppercase initial, for example `Book.pdf` -> `B/`.
- Filenames beginning with a digit are grouped under `0-9/`.
- Hidden names beginning with `.`, names beginning with punctuation, and trailing-dot names are grouped under `Misc/`.

### Extension mode

- Extensions are lowercased, so `.JPG` and `.jpg` both use `jpg/`.
- Files without an extension are skipped.
- A trailing dot is grouped under `Misc/`.

## Safety

The utility is in dry-run mode unless `--run` is provided. Always preview the proposed moves before executing them. In run mode, an existing destination file is not overwritten; instead, the utility searches for an available filename and adds a numeric suffix.
