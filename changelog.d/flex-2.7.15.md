### Fixed

- Fix regenerating the parsers and scanners with flex 2.7.15, whose C++
  skeleton the allocation-failure patch did not recognize; the checked-in
  scanners are regenerated with it and still free their blocks when an
  allocation fails.
