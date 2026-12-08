### Fixed

- The Docker images and the macOS release binaries build ICU from the
  zorba-processor fork at tag `release-78.3-zorba.2`. When an allocation failed
  while ICU compiled a regular expression with a character class, the
  compilation could succeed with a class that matched less or nothing, so
  `fn:matches()` and the other regular expression functions returned a wrong
  result with no error; the query now fails as out of memory.
- When ICU's backtrack stack overflowed or could not be allocated while it
  matched, `fn:matches()`, `fn:replace()`, `fn:tokenize()` and
  `fn:analyze-string()` took it as no match; they now raise `zerr:ZXQP0001`,
  and an allocation failure that ICU reports as such raises out of memory.
