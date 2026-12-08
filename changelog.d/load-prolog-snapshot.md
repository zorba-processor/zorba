### Fixed

- A failed `StaticContext::loadProlog()` leaves the static context and its
  children as they were before the call. Before, the declarations the prolog
  bound before the error (namespaces, variables, default namespaces, options,
  base URI, collation and the other prolog settings) stayed in the context and
  changed the meaning of later queries, and every later `loadProlog()` on that
  context failed with XQST0049. A corrected prolog, including one that
  declares functions with the same names, now loads into the same context.
  The failed compilation is freed when the call returns.
