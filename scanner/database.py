from pathlib import Path
from musictypes import BandInfo, AlbumInfo, LooseSongInfo, AlbumSongInfo
import importlib.resources as resources
import sqlite3


class Database:

    # db_file must be a path that DOES NOT EXIST
    def __init__(self, db_file: Path):
        self.db_file = db_file
        assert not db_file.exists()

    def __enter__(self):
        self.cx = sqlite3.connect(self.db_file)

        schema_file = resources.files("resources").joinpath("schema.sql")
        with schema_file.open("r") as file:
            schema = file.read()
            self.cx.executescript(schema)
        return self

    def __exit__(self, _, __, ___):
        self.cx.commit()

    def _insert(self, statement, params) -> int:
        cursor = self.cx.cursor()
        cursor.execute(statement, params)
        return cursor.lastrowid

    def _select_one(self, select_statement, params):
        cursor = self.cx.cursor()
        cursor.execute(select_statement, params)
        return cursor.fetchone()

    def _get_location_id(self, location_name: str, parent_id: int | None) -> int | None:
        if parent_id:
            stmt = "SELECT id FROM Location WHERE name = ? AND parentId = ?"
            params = (location_name, parent_id)
            result = self._select_one(stmt, params)
        else:
            stmt = "SELECT id FROM Location WHERE name = ? AND parentId IS NULL"
            params = (location_name, )
            result = self._select_one(stmt, params)
        if result:
            (loc_id, ) = result
            return loc_id

    def _add_location(self, name: str, parent_id: int | None) -> int:
        stmt = "INSERT INTO Location (name, parentId) VALUES (?, ?)"
        params = (name, parent_id)
        return self._insert(stmt, params)

    def _add_band_locations(self, band_id: int, location_spec: [[str]]):
        for location_path in location_spec:
            parent_id = None
            for location in location_path:
                this_id = self._get_location_id(location, parent_id)
                if not this_id:
                    this_id = self._add_location(location, parent_id)

                get_stmt = "SELECT * FROM BandLocation WHERE bandId = ? and locationId = ?"
                get_params = (band_id, this_id)
                get_result = self._select_one(get_stmt, get_params)
                if not get_result:
                    ins_stmt = "INSERT INTO BandLocation (bandId, locationId) VALUES (?, ?)"
                    ins_params = (band_id, this_id)
                    self._insert(ins_stmt, ins_params)
                parent_id = this_id

    def add_band(self, info: BandInfo) -> int:
        stmt = "INSERT INTO Band (name, sortName) VALUES (?, ?)"
        params = (info.name, info.sort_name)
        band_id = self._insert(stmt, params)
        self._add_band_locations(band_id, info.location_paths)
        return band_id

    def add_album(self, info: AlbumInfo, band_id: int) -> int:
        stmt = "INSERT INTO Album (name, year, yearOrdinal, bandId) VALUES (?, ?, ?, ?)"
        params = (info.name, info.year, info.year_ordinal, band_id)
        return self._insert(stmt, params)

    def _add_song(self, name, path, year, year_ordinal, band_id, album_id, track_index) -> int:
        stmt = "INSERT INTO Song (name, path, year, yearOrdinal, bandId, albumId, trackIndex) VALUES (?, ?, ?, ?, ?, ?, ?)"
        params = (name, str(path), year, year_ordinal, band_id, album_id, track_index)
        return self._insert(stmt, params)

    def add_loose_song(self, info: LooseSongInfo, band_id: int) -> int:
        return self._add_song(info.name, info.path, info.year, info.year_ordinal, band_id, None, None)

    def add_album_song(self, info: AlbumSongInfo, band_id: int, album_id: int, album_info: AlbumInfo) -> int:
        return self._add_song(info.name, info.path, album_info.year, album_info.year_ordinal, band_id, album_id, info.track_index)
