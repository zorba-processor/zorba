### Fixed

- Fix a use of freed memory when a query updates a collection with an
  automatically maintained index after another query on the same static
  context maintained that index and was closed: the index maintenance plan
  kept running in the state of the first query.
