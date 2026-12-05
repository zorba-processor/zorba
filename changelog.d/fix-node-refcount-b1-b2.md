### Fixed

- In the multithreaded build, copying or releasing an API item of a node no
  longer writes into freed memory when another thread deletes or replaces the
  node at the same time and its document is freed, and the ZDDY0015 check
  reads a document's reference count without a data race.
