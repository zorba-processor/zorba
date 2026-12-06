### Changed

- Parsing JSON text hands the members of each object and array it builds over
  to that object or array instead of copying and releasing them, which saves
  two reference count updates per member.
