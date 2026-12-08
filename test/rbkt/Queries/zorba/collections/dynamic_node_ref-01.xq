import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";

ddl:create(xs:QName("ddl:bar"));
let $x := dml:apply-insert-last(xs:QName("ddl:bar"), <a>1</a>)
return ref:dereference(ref:reference($x))
