# MP3 Tag Reader and Editor (C)

A command-line application written in C to read and edit common metadata fields in MP3 files using ID3 tags.

## Features

- View the title, artist, album, year, genre, and comment.
- Edit the title, artist, album, year, genre, and comment.
- Add a year or genre frame when it is not already present.
- Preserve the MPEG audio stream while updating the ID3 tag.
- Use a temporary output file before replacing the original MP3.
- Run automated tests with one command and without manual input.

## Supported format and limitations

- The editor supports **ID3v2.4.0** tags with no tag-level flags set.
- Text frames written by this application use the ID3 single-byte ISO-8859-1 encoding (encoding byte `0`). Use text representable in that encoding; UTF-8 text is not converted.
- The year option writes the ID3v2.4 `TDRC` frame. The viewer also recognizes the older `TYER` frame when reading.
- The comment editor writes an English (`eng`) `COMM` frame with an empty description.
- The application edits the first matching frame. If the year or genre frame is absent, it adds it. Other missing fields are reported as not found.
- Compressed/encrypted frames, unsynchronisation, extended headers, footer flags, and other ID3 versions are outside the current scope.
- This is an educational portfolio project, not a full-featured ID3 library or a production audio-tagging tool. Keep a backup of important audio files before editing.

## Requirements

- GCC or another C11-compatible compiler
- GNU Make
- Bash (for the automated test script)

Optional: FFmpeg can be used to independently check that the sample audio remains decodable after metadata edits.

## Build

```bash
make
```

This creates the `mp3tag` executable.

## Usage

View metadata:

```bash
./mp3tag -v assets/sample.mp3
```

Edit a field (the program prompts for the new value):

```bash
./mp3tag -e -t assets/sample.mp3   # Title
./mp3tag -e -A assets/sample.mp3   # Artist
./mp3tag -e -a assets/sample.mp3   # Album
./mp3tag -e -y assets/sample.mp3   # Year
./mp3tag -e -c assets/sample.mp3   # Genre
./mp3tag -e -C assets/sample.mp3   # Comment
```

**Important:** editing changes the specified MP3 file. To preserve the original sample, copy it first:

```bash
cp assets/sample.mp3 sample-working-copy.mp3
./mp3tag -e -t sample-working-copy.mp3
./mp3tag -v sample-working-copy.mp3
```

## Automated tests

Run:

```bash
make test
```

The test script creates temporary copies and removes them when it finishes. It does not modify `assets/sample.mp3` and does not require interactive input.

The current test suite checks:

- Reading existing title, artist, album, and comment frames
- Safe display of missing year and genre fields
- Editing title, artist, album, and comment
- Adding missing year and genre frames
- Rejection of an invalid edit option
- Rejection of an unsupported/invalid ID3 file

## Sample audio fixture

`assets/sample.mp3` is an original, locally synthesized short melody encoded as MP3. It is not a commercial song or a third-party music recording. Its initial ID3v2.4 metadata includes title, artist, album, and comment fields. Year and genre are intentionally absent so the test suite can verify adding those frames.

See [`assets/SAMPLE-AUDIO-NOTE.txt`](assets/SAMPLE-AUDIO-NOTE.txt) for details.

## Project structure

```text
MP3_Tag_Reader_Editor/
├── assets/
│   ├── sample.mp3
│   └── SAMPLE-AUDIO-NOTE.txt
├── tests/
│   └── run_tests.sh
├── edit.c
├── edit.h
├── main.c
├── view.c
├── view.h
├── Makefile
├── README.md
├── TEST-REPORT.md
└── .gitignore
```

## Portfolio and licensing note

Published for portfolio demonstration and educational review. No separate software license is provided with this repository.

The sample audio is a locally generated synthetic test tone and is included as a test fixture.

## Author

Tilak Naidu R  
GitHub: [Tilak050](https://github.com/Tilak050)
