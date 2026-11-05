# Utils

The "utils" module holds classes/functions that are of general use throughout the entire codebase.

The main items relate to text handling and concurrency.

## Concurrency

This module provides mechanisms for threads to exchange information safely.

`ConcurrentQueue` provides a way for one thread to make announcements, and pass data, to other threads.

`SharedStorage` provides a way for multiple threads to read/modify the same data without interfering with one another.

## Text Handling

`UnicodeString` is a simple string class designed to avoid common misuses, misunderstandings, and bugs related to how
text is stored on a computer.  This is done at the expense of ease-of-use. But, this is worthwhile for this app, since
we don't do a ton of text processing.
