# Collection

`CollectionApi` is the main API through which the frontend accesses the music collection.

The `MusicCollection` class implements the `CollectionApi`, plus also adds more convenience functions. The `MusicCollection` class is used directly by the audio player.

This module acts as a bridge between the "database" layer, and the rest of the app, providing APIs and object types that 
more closely align to what the rest of the app wants to do.
