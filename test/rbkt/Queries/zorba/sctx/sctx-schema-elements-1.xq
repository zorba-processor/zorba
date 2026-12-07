import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";
import schema namespace types = "http://www.zorba-xquery.com/types" at "types.xsd";

sctx:in-scope-element-declarations() = xs:QName("types:myProduct"),
sctx:in-scope-element-declarations() = xs:QName("xs:myProduct"),
sctx:in-scope-element-declarations() = xs:QName("types:mySimpleType")
