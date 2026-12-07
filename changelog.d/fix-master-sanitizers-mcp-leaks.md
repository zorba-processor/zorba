### Fixed

- Fix memory leaks when an allocation fails while a query compiles: in the
  parser (a list or other node built by a grammar rule, when a later
  allocation of the same rule fails), in the call graph of the functions, and
  in the analysis of where constructed nodes come from.
- Fix a leak when an updating function is declared with an empty body.
