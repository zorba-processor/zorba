import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";

declare variable $test := "test";

sctx:in-scope-variables() = xs:QName("test")
