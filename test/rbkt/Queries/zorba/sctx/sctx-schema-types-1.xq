import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";
import schema namespace types = "http://www.zorba-xquery.com/types" at "types.xsd";

count(sctx:in-scope-schema-types()) > 5
