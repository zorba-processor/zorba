import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";
import schema namespace types = "http://www.zorba-xquery.com/types" at "types.xsd";

sctx:in-scope-schema-types() = xs:QName("types:myComplex"),
sctx:in-scope-schema-types() = xs:QName("types:person"),
sctx:in-scope-schema-types() = xs:QName("types:myProduct"),
sctx:in-scope-schema-types() = xs:QName("types:custGroup")
