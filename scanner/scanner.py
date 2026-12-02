from abc import ABC, abstractmethod
from musictypes import BandInfo, AlbumInfo, AlbumSongInfo, LooseSongInfo
from database import Database


def show_progress(done: int, total: int):
    pct = float(done) / total
    size = 40
    num_blocks = int(size * pct)
    blocks = "=" * num_blocks
    spaces = " " * (size - num_blocks)
    print(f"Scanning [{blocks}{spaces}] {done} of {total} bands", end="\r", flush=True)

class GenericScanner(ABC):

    def __init__(self, db: Database):
        self.db = db

    @abstractmethod
    def get_all_band_tokens(self) -> [str]:
        pass

    @abstractmethod
    def get_album_tokens_for_band(self, band_token: str) -> [str]:
        pass

    @abstractmethod
    def get_loose_song_tokens_for_band(self, band_token: str) -> [str]:
        pass

    @abstractmethod
    def get_song_tokens_for_album(self, album_token: str) -> [str]:
        pass

    @abstractmethod
    def get_band_info(self, band_token: str) -> BandInfo:
        pass

    @abstractmethod
    def get_album_info(self, album_token: str) -> AlbumInfo:
        pass

    @abstractmethod
    def get_loose_song_info(self, song_token: str) -> LooseSongInfo:
        pass

    @abstractmethod
    def get_album_song_info(self, song_token: str) -> AlbumSongInfo:
        pass

    def scan(self) -> None:
        all_bands = self.get_all_band_tokens()
        num_processed = 0;
        total_to_process = len(all_bands)
        for band in all_bands:
            show_progress(num_processed, total_to_process)
            num_processed += 1
            band_data = self.get_band_info(band)
            band_id = self.db.add_band(band_data)
            for song in self.get_loose_song_tokens_for_band(band):
                song_data = self.get_loose_song_info(song)
                self.db.add_loose_song(song_data, band_id)
            for album in self.get_album_tokens_for_band(band):
                album_data = self.get_album_info(album)
                album_id = self.db.add_album(album_data, band_id)
                for song in self.get_song_tokens_for_album(album):
                    song_data = self.get_album_song_info(song)
                    self.db.add_album_song(song_data, band_id, album_id, album_data)
        show_progress(total_to_process, total_to_process)
        print("\nDone.\n")
