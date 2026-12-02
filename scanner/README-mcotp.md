# The Naming Convention of The People

This document specifies the rules for a MCotP-conformant music storage area.

Any collection following these rules should be accepted as-is by this scanner.

## General Rules

Each song is stored in a separate file (subject to rules below)

All song files are stored in a single directory tree (subject to rules below)

The directory tree needs to be stored on a modern filesystem that supports long and usable filenames. Specifically:

  - The fs must allow names of at least 250 bytes
  - All Unicode characters must be supported, with the possible exceptions of:
    - forward slash
    - null
    - unprintable control characters

When another rule would cause the filename to be too long, the name should be truncated to fit the limits of the filesystem.

When another rule would cause the filename to have illegal characters (e.g. a forward slash), then the offending characters get replaced by dashes.


## Directory and Filename structures


### Top-Level (Bands)
At the top level of the directory tree, each Band/Artist gets its own separate directory.  The name of this directory is the name of the band, with the following exceptions:

- If the band's name starts with "The ", then this substring should be dropped from the directory name
  - Exception: The band The The gets the directory name `The The`
- The band Anthrax gets the directory name `Basket Full Of Puppies`

### Second-Level (Band contents)

There are three things than can be stored inside each band directory: metadata files, album directories, and "loose" song files, all described below.

#### Metadata Files

Each band may have a JSON file called `metadata.json`, which contains mostly-arbitrary data about the artist.

This file should contain a single JSON object. Explicitly-supported files are listed below, but other custom fields may also be added in future.

- "name": The name of the band (a string). Intended for use when the name of the band does not exactly match the name of the directory.
- "sortName": A string specifying how the band name should be treated for sorting purposes. Intended for use for band names with numerals and special characters, etc. Examples might include "Ten Thousand Maniacs" for 10,000 Maniacs, "Husker Du" for "Hüsker Dü", "DRI" for "D.R.I.", etc.
- "location". A location spec, as defined below

##### Location Spec

A "location name" is the string name of a single location associated with a band. For example `"Edmonton"`.

A "location trail" is a JSON array of location names, where the first represents the largest area, and each other one is a sub-area of its predecessor. For example `["Canada", "Prairies", "Alberta", "Edmonton"]`

A "location spec" is either a single "location trail", or a JSON array of two or more location trails. The array option is used whenever a band has more than one relevant home location.


#### Album Directories

Each album that we have songs for will get its own directory. The directory is named as followed:

- If the release year of the album is not known, then the directory name is simply the name of the album
- Otherwise, the release year (a 4-digit number) is prepended, separated from the album name by a space, then a dash, then another space. (e.g. `1985 - Fegmania!`)
- If the same band has multiple releases in the same year (albums or "loose songs", described below), then a lowercase letter may be placed directly after the year to indicate the order of releases.  (e.g. `1984a - My War` and `1984b - Slip It In`)


#### Loose Songs

A song that was not on an album, or a song for which album information is not known, is considered a "loose song".  Loose song files are stored at the same level as album directories and metadata files.

Rules are similar to albums

- If the year is not known, then the filename is the name of the song, followed by a period, followed by a file extension (e.g. `Don't Lie To Me.mp3`)
- If the year is known, then the 4-digit year is prepended, separated from the name by a space, then a dash, then another space (e.g. `1970 - Hey Jude.mp3`)
- If the band has multiple loose songs and/or albums from the same year, then a lowercase letter may be appended to the year to indicated release order. (e.g. `1985c - Rubber Ring.mp3`)


### Third-Level (Album Contents)

Songs that are known to appear on a released album all go into the album directory.

The song file is named using the track number, then a space, then a dash, then a space, then the song name, then a period, then an extension representing the type of file.  The track number should be zero-padded as necessary, so that every song on an album contains the same number of digits (e.g. `06 - Human Cannonball.mp3`).


## Other Files

Any other files (music or otherwise) that do not fit into the above structure may be included as well. However, the filename's "stem" (the part before the extension) must be enclosed in square brackets.  (e.g. `[1994 - Live Bootleg From Atlanta]`)

Likewise, a song or album that has an alternate version or otherwise needs some sort of disambiguation can recieve a comment in square brackets (e.g. `1977 - In Color [Albini remix]`, `1989 - I Was Born In A Laundromat [single edit].mp3`)
