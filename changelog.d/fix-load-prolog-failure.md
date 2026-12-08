### Fixed

- Fix a crash (use after free) when a query was compiled against a static
  context whose `StaticContext::loadProlog()` had failed: the functions the
  prolog declared before the error stayed in the context, but their compiled
  bodies were freed with the failed compilation.
