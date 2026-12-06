### Changed

- `fn:distinct-values`, `group by`, `order by` and the value set functions of
  the seq module (`seq:value-union`, `-intersect`, `-except`) compare two items
  of the same type without taking a reference to each, which saves four
  reference count updates per comparison. Items of different types are cast
  as before. Results and errors are unchanged.
