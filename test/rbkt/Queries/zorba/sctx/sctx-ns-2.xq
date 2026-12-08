import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";

declare namespace test = "http://www.zorba-xquery.com/test";

sctx:statically-known-namespaces() = "sctx", sctx:statically-known-namespaces() = "test", sctx:statically-known-namespaces() = "namespace-not-declared"
