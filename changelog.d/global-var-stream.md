### Changed

- At `-O1` and `-O2`, in a query compiled for serialization only
  (`Zorba_CompilerHints::for_serialization_only`, the `zorba` command line and
  the MCP server by default, or `declare option zorba-optim:enable
  "for-serialization-only"`), a global variable whose only reference is the
  domain of the first `for` or window clause of the query body (after `let`
  clauses only) is computed in that domain, streamed, instead of being
  materialized before the body runs: `declare variable $events :=
  parse-json(...)` followed by `for $e in $events ...` now uses the memory of
  the `let` form. Results and errors are those of `-O0`, except that when more
  than one error can be raised, an error of the variable can give way to one
  of a global declared after it or of the query body. Without the hint, the
  variable is materialized as before, and `DynamicContext::getVariable` and
  XQC `get_variable` return its value after execution. With the hint, reading
  such a variable after execution raises `XQDY0054`. `zorba
  --serialize-only-query false` compiles without the hint; its default is now
  true.
