### Changed

- A namespace prefix or default collation set through the `StaticContext`
  API (`addNamespace`, `setDefaultCollation`) is overridden by a prolog that
  declares the same prefix or a default collation, also when the prolog is
  loaded into that context with `loadProlog`; before, `loadProlog` raised
  XQST0033 / XQST0038. Two declarations within one prolog still raise
  XQST0033 / XQST0038.
