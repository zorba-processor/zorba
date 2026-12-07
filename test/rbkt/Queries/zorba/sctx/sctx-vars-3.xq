import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";

declare variable $test := "test";

count(sctx:in-scope-variables())
