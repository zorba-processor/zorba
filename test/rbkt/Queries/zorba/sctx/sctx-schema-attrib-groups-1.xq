import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";
import schema namespace types = "http://www.zorba-xquery.com/types" at "types.xsd";

sctx:in-scope-attribute-groups() = xs:QName("types:personattr"),
sctx:in-scope-attribute-groups() = xs:QName("xs:personattr"),
sctx:in-scope-attribute-groups() = xs:QName("types:custGroup")
