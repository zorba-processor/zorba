import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";

(: The reference of a JSON collection root that dml:delete deleted does not
   resolve. :)

ddl:create(xs:QName("local:c"));
dml:insert-last(xs:QName("local:c"), { "a" : 1 });
variable $r := ref:reference(dml:collection(xs:QName("local:c")));
dml:delete(dml:collection(xs:QName("local:c")));
dml:insert-last(xs:QName("local:c"), { "b" : [ 1, 2, 3 ] });
[ ref:dereference($r) ]
