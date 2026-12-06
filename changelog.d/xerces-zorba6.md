### Changed

- In builds with `ZORBA_FOR_ONE_THREAD_ONLY=OFF`, validations of list types and
  of types with a pattern facet run in parallel too; before, they waited for
  each other. With the Xerces-C fork (`v3.3.0-zorba.6`), validating with a
  schema no longer writes into it.

### Fixed

- Fix the process ending (`terminate` with Xerces-C's `OutOfMemoryException`)
  when memory runs out while a schema is released, for example at the end of a
  query that imports one: Xerces-C freed a content model with a stack it had to
  allocate. Fixed in the Xerces-C fork used by the Linux images.
