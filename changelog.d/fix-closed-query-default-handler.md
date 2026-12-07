### Fixed

- Fix a crash when a method is called on a closed query (`XQuery::close()`)
  that has the default diagnostic handler: the call now raises `ZAPI0006`
  (XQuery already closed) to the caller.
