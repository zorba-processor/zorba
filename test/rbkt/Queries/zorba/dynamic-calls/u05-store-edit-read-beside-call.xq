(: dml:edit through a function item changes a node of a collection and keeps its identity. $n is a let variable, which no assignment can change, so the count of its children next to the call is not a read of a state: it is not hoisted only because the body has a call that can have a side effect, and reads them per tuple. :)
import module namespace e = "https://zorba-processor.github.io/zorba/tests/dynamic-calls-index" at "e16-index-probe.xqlib";
import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";
import module namespace iddl = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:sequential function local:grow($k) { dml:edit(dml:collection(xs:QName("e:foo"))[1], <a id="1">{for $j in 1 to $k return <b/>}</a>); };
declare variable $f := local:grow#1;
ddl:create(xs:QName("e:foo"));
iddl:create(xs:QName("e:by-id"));
dml:insert(xs:QName("e:foo"), <a id="1"/>);
let $n := dml:collection(xs:QName("e:foo"))[1]
return for $i in 1 to 3 return ($f($i), count($n/b))
