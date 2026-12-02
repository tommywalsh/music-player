from dataclasses import dataclass
from pathlib import Path


@dataclass
class BandInfo:
    name: str
    sort_name: str

    # A location path is a list of string, like ["us", "ma", "western_ma", "northampton"]
    # Most bands have one location but some have more than one
    # Thus, this is a list of lists of strings
    location_paths: [[str]]


@dataclass
class AlbumInfo:
    name: str
    year: int | None
    year_ordinal: int | None


@dataclass
class LooseSongInfo:
    name: str
    path: Path
    year: int | None
    year_ordinal: int | None


@dataclass
class AlbumSongInfo:
    name: str
    path: Path
    track_index: int | None
