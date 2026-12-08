(: icddl:activate in the modify clause activates an integrity constraint. :)
import module namespace t = "https://zorba-processor.github.io/zorba/tests/transform-targets" at "targets.xqlib";
import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace icddl = "https://zorba-processor.github.io/zorba/modules/store/static/integrity-constraints/ddl";
ddl:create(xs:QName("t:c"));
copy $c := <x/>
modify icddl:activate(xs:QName("t:ic"))
return $c
