(: idml:refresh-index in the modify clause refreshes an index. :)
import module namespace t = "https://zorba-processor.github.io/zorba/tests/transform-targets" at "targets.xqlib";
import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace iddl = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";
import module namespace idml = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/dml";
ddl:create(xs:QName("t:c"));
iddl:create(xs:QName("t:idx"));
copy $c := <x/>
modify idml:refresh-index(xs:QName("t:idx"))
return $c
