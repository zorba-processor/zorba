### Changed

- Configuring with `ZORBA_FOR_ONE_THREAD_ONLY=OFF` fails unless Xerces-C is
  the zorba-processor fork at tag `v3.3.0-zorba.6` or later. With stock
  Xerces-C, threads validating list or pattern values against one schema
  race. Single-threaded builds accept any supported Xerces-C.
