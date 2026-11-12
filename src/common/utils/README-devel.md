# Utils

The "utils" module holds classes/functions that are of general use throughout the entire codebase.

The main items relate to text handling and concurrency.

## Concurrency

This module provides mechanisms for threads to exchange information safely.

`ConcurrentQueue` provides a way for one thread to make announcements, and pass data, to other threads.

`SharedStorage` provides a way for multiple threads to read/modify the same data without interfering with one another.

## Text Handling

`UnicodeString` is a simple string class designed to avoid common misuses, misunderstandings, and bugs related to how
text is stored on a computer.

Basically, this class forces the programmer to keep a clear distinction between three totally distinct concepts that are often confused/conflated:

  - The individual bytes used to represent the string (in memory or on storage) in some particular encoding.
  - The Unicode codepoints that the text is comprised of.
  - The visual "characters" that are experienced by the end user when the text is displayed.

For example, consider the string "n̈" (A single lowercase N with an umlaut/diaeresis):
  
  - From the end user's point of view, this is **one** single "character".
  - This string is represented by **two** Unicode codepoints (U+6E and U+A8)
  - The string would be represented by **three** UTF-8 bytes (6e c2 a8)


This is done at the expense of ease-of-use. For example, there are no silent "helpful" conversions from `char*` or `std::string`, and there is no generic `length` method. In cases like this, the programmer must be explicit about whether we're dealing with bytes, codepoints, or visual "characters".

This is worthwhile expense for this app, since we don't do a ton of text processing, and this lets us avoid a whole class of common text bugs.
