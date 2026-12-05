### Fixed

- A saved plan that uses a collation of the root static context (such as the
  default codepoint collation) refers to that collator when it is loaded,
  instead of creating a copy that nothing frees. Saved plans are version 31;
  plans saved by earlier versions are rejected.
- A build with assertions no longer aborts when the QName pool evicts a name
  whose prefix-less form is immortal, such as the JSONiq null type name.
