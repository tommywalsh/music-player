from scanner import GenericScanner
from pathlib import Path
from musictypes import BandInfo, AlbumInfo, AlbumSongInfo, LooseSongInfo
from database import Database
import json
import re


ALBUM_WITH_YEAR_AND_ORDINAL_REGEX = re.compile(r"^(\d\d\d\d)(.) - (.+)$")
ALBUM_WITH_YEAR_ONLY_REGEX = re.compile(r"^(\d\d\d\d) - (.+)$")
LOOSE_SONG_WITH_YEAR_AND_ORDINAL_REGEX = re.compile(r"^(\d\d\d\d)(.) - (.+)$")
LOOSE_SONG_WITH_YEAR_REGEX = re.compile(r"^(\d\d\d\d) - (.+)$")
ALBUM_SONG_WITH_TRACK_INDEX_REGEX = re.compile(r"^(\d+) - (.+)$")


def is_band_dir(dir_entry: Path) -> bool:
    return dir_entry.is_dir() and not dir_entry.name.startswith("[")


def is_album_dir(album_entry: Path) -> bool:
    return album_entry.is_dir() and not album_entry.name.startswith("[")


# TODO: have a list of acceptable suffixes. If we find a file that doesn't match, add a warning?
def is_song_file(song_entry: Path) -> bool:
    return song_entry.is_file() and song_entry.suffix != ".json"


def read_band_metadata(band_dir: Path):
    metadata_file = band_dir / "metadata.json"
    if metadata_file.is_file():
        with open(metadata_file, 'r') as file:
            return json.load(file)
    return None


def decompose_single_location(location_spec: str) -> [str]:
    return location_spec.split("/")


def scan_band_dirs(root: Path) -> [Path]:
    return [d for d in root.iterdir() if is_band_dir(d)]


def scan_album_dirs(band_dir: Path) -> [Path]:
    return [d for d in band_dir.iterdir() if is_album_dir(d)]


def scan_loose_songs(band_dir: Path) -> [Path]:
    return [f for f in band_dir.iterdir() if is_song_file(f)]


def scan_album_songs(album_dir: Path) -> [Path]:
    return [f for f in album_dir.iterdir() if is_song_file(f)]


def get_band_data(band_dir: Path) -> BandInfo:
    info = BandInfo(
        name=band_dir.name,
        sort_name=band_dir.name,
        location_paths=[]
    )

    metadata = read_band_metadata(band_dir)
    if metadata:
        if "name" in metadata:
            info.name = metadata["name"]
        if "sortName" in metadata:
            info.sort_name = metadata["sortName"]
        if "location" in metadata:
            location_spec = metadata["location"]
            # A single location path is a list of strings
            # A location spec can either be a single location path, or a list of location paths
            #   (that is, a list of lists of strings)
            if len(location_spec) > 0:
                if isinstance(location_spec[0], list):
                    info.location_paths = location_spec
                else:
                    info.location_paths = [location_spec]
    return info


def get_album_data(album_dir: Path) -> AlbumInfo:
    info = AlbumInfo(
        name=album_dir.name,
        year=None,
        year_ordinal=None
    )

    ordmatch = re.fullmatch(ALBUM_WITH_YEAR_AND_ORDINAL_REGEX, album_dir.name)
    if ordmatch:
        info.year = ordmatch.group(1)
        info.year_ordinal = ord(ordmatch.group(2).lower()) - ord('a')
        info.name = ordmatch.group(3)
    else:
        yearmatch = re.fullmatch(ALBUM_WITH_YEAR_ONLY_REGEX, album_dir.name)
        if yearmatch:
            info.year = yearmatch.group(1)
            info.name = yearmatch.group(2)

    return info


def get_loose_song_data(song_file: Path) -> LooseSongInfo:
    info = LooseSongInfo(
        name=song_file.stem,
        path=song_file,
        year=None,
        year_ordinal=None
    )

    match = re.fullmatch(LOOSE_SONG_WITH_YEAR_AND_ORDINAL_REGEX, song_file.stem)
    if match:
        info.name = match.group(3)
        info.year = match.group(1)
        info.year_ordinal = match.group(2)
    else :
        match = re.fullmatch(LOOSE_SONG_WITH_YEAR_REGEX, song_file.stem)
        if match:
            info.name = match.group(2)
            info.year = match.group(1)
    # TODO: raise warning if loose song does not have a year?

    return info


def get_album_song_data(song_file: Path) -> AlbumSongInfo:
    info = AlbumSongInfo(
        name=song_file.stem,
        path=song_file,
        track_index=None
    )

    match = re.fullmatch(ALBUM_SONG_WITH_TRACK_INDEX_REGEX, song_file.stem)
    if match:
        info.name = match.group(2)
        info.track_index = int(match.group(1))

    return info


class McotpScanner(GenericScanner):

    def __init__(self, database: Database, root: Path):
        super().__init__(database)
        self.root = root

    def get_all_band_tokens(self) -> [str]:
        return [str(p) for p in scan_band_dirs(self.root)]

    def get_loose_song_tokens_for_band(self, band_token: str) -> [str]:
        band_dir = Path(band_token)
        return [str(p) for p in scan_loose_songs(band_dir)]

    def get_song_tokens_for_album(self, album_token: str) -> [str]:
        album_dir = Path(album_token)
        return [str(p) for p in scan_album_songs(album_dir)]

    def get_album_tokens_for_band(self, band_token: str) -> [str]:
        band_dir = Path(band_token)
        return [str(p) for p in scan_album_dirs(band_dir)]

    def get_band_info(self, band_token: str) -> BandInfo:
        band_dir = Path(band_token)
        return get_band_data(band_dir)

    def get_album_info(self, album_token: str) -> AlbumInfo:
        album_dir = Path(album_token)
        return get_album_data(album_dir)

    def get_loose_song_info(self, song_token: str) -> LooseSongInfo:
        song_file = Path(song_token)
        return get_loose_song_data(song_file)

    def get_album_song_info(self, song_token: str) -> AlbumSongInfo:
        song_file = Path(song_token)
        return get_album_song_data(song_file)
