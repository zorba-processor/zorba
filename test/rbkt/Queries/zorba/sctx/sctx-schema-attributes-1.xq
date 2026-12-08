import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";
import schema namespace types = "http://www.zorba-xquery.com/types" at "types.xsd";

sctx:in-scope-attribute-declarations() = xs:QName("types:myAttribute"),
sctx:in-scope-attribute-declarations() = xs:QName("xs:myAttribute"),
sctx:in-scope-attribute-declarations() = xs:QName("xs:myComplex"),
sctx:in-scope-attribute-declarations() = xs:QName("types:myComplex"),
sctx:in-scope-attribute-declarations() = xs:QName("types:myProduct")

