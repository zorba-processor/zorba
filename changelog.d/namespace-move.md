### Breaking changes

- The Zorba namespaces move from `http://zorba.io/` to
  `https://zorba-processor.github.io/zorba/` with the same paths (modules,
  annotations, options, features, warnings, errors, collations, ...):
  `zorba.io` belongs to the original team and expires on 2027-02-15. Errors
  and warnings are raised in the new namespaces, and the bundled modules are
  installed under the path derived from the new URIs
  (`io/github/zorba-processor/zorba/...`). A catch clause that names the old
  errors namespace (`http://zorba.io/errors`) no longer matches Zorba's
  errors; neither does any other name written with an old namespace outside
  the places listed below, such as an element that a module returns, matched
  through a prefix declared with the old namespace.

### Changed

- The old namespaces under `http://zorba.io/` and `http://www.zorba.io/`
  remain accepted as aliases of the new ones in module imports and module
  declarations, schema imports, `declare option` and the options of the C++
  API, annotations, feature and warning names in options, collation URIs,
  `SecurityPolicy::addNativeModule()`, and the options elements of
  `x:parse`, `x:canonicalize`, `xqd:xqdoc` and `xqd:xqdoc-content`, so
  existing queries keep working. Like `zorba.io`, modules and schemas under
  `https://zorba-processor.github.io/zorba/` are never fetched over the
  network.
