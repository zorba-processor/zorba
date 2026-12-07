### Fixed

- In builds with `ZORBA_FOR_ONE_THREAD_ONLY=OFF`, fix a deadlock between a
  thread that closes a query while the query's result iterator is open and
  another thread that calls the same query (for example `clone()` or
  `getStaticContext()`) while the store is held for writing or a writer waits
  for it (an updating query, or the iterator of a sequential or updating
  query).
