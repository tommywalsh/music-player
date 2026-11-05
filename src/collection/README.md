# Collection

The "collection" module is the main API through which the rest of the app accesses the music collection.

This acts as a bridge between the "database" layer, and the rest of the app, providing APIs and object types that 
more closely align to what the rest of the app wants to do.


## Types

`PropValue` is the basic type upon which most of the others are built. This models a value as a 2-tuple: an integer
ID, and a text representation of the value.

Generally, the ID is used for internal operations/requests/command, and the text is what is displayed on-screen to 
the end user.

`SongInfo` represents most things the app would want to know about a song: What album is it on? What year did it come
out? Which band performed it?, etc.

The idea is that this `SongInfo` object should be sufficient to fill the UI with user-visible information as a song is
playing, although additional user actions might require more information later.


## Music Collection

The MusicCollection class provides methods for looking up information from the music collection.

For example, if you have a band's ID, and you want a list of all of their albums, you'd call 
`get_albums_for_band(bandID)`, which would return to you a list of `PropValue` objects, each representing an album.

This class may be accessed by any thread at any time
