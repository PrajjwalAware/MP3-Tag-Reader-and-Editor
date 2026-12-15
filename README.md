# MP3 Tag Reader and Editor

A command-line C application for reading and updating selected metadata frames in MP3 files that use ID3 tags.

## Features

- Reads and displays supported metadata fields: title, artist, album, year, track, genre and comment.
- Updates a selected metadata frame from a command-line argument.
- Parses the ID3 header and frame information.
- Displays a help menu with supported commands.

## Supported Commands

View metadata:

```bash
./mp3_tag_editor -v song.mp3
```

Edit a field:

```bash
./mp3_tag_editor -e song.mp3 -t "New Title"
```

Available modifiers:

| Modifier | Metadata field |
|---|---|
| `-t` | Title |
| `-T` | Track |
| `-a` | Artist |
| `-A` | Album |
| `-y` | Year |
| `-c` | Comment |
| `-g` | Genre |

Display help:

```bash
./mp3_tag_editor -h
```

## Build

Compile the C source files from the repository root:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic main.c edit.c validate.c view.c -o mp3_tag_editor
```

Use your own MP3 file as the input:

```bash
./mp3_tag_editor -v path/to/song.mp3
```

## Implementation

The code is organized into separate modules for viewing metadata, editing frames, validating command-line arguments and shared type declarations. It uses standard C file I/O in binary mode and dynamic memory allocation for frame data.

## Project Structure

- `main.c` — command-line entry point and operation dispatch.
- `view.c`, `view.h` — ID3 metadata reading and display.
- `edit.c`, `edit.h` — metadata frame update logic.
- `validate.c`, `validate.h` — argument validation.
- `types.h` — shared status and operation enums.

## Important Notes

- Work on a copy of an MP3 file first. Editing modifies the input file.
- The implementation supports selected ID3 text frames; it is not a general-purpose MP3 metadata library.
- Do not commit personal music files or generated executables. Use your own test audio locally.
- The repository currently contains a legacy `mp3sub/` duplicate source directory; the root-level source files are the documented build path.

## Author

Prajjwal Madhav Aware — [GitHub](https://github.com/PrajjwalAware)
