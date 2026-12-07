(: The message of XUDY0014 names what the target is: a node, a collection, an
   index, an integrity constraint or a document. :)
import module namespace t = "https://zorba-processor.github.io/zorba/tests/transform-targets" at "targets.xqlib";
import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace iddl = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";
import module namespace icddl = "https://zorba-processor.github.io/zorba/modules/store/static/integrity-constraints/ddl";
import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";
declare namespace err = "http://www.w3.org/2005/xqt-errors";
ddl:create(xs:QName("t:c"));
doc:put("https://zorba-processor.github.io/zorba/tests/transform-targets/doc.xml", document { <a/> });
let $outside := <o/>
return string-join((
  try { copy $c := <x/> modify rename node $outside as "z" return $c }
  catch * { $err:code || ": " || $err:description },
  try { copy $c := <x/> modify ddl:delete(xs:QName("t:c")) return $c }
  catch * { $err:code || ": " || $err:description },
  try { copy $c := <x/> modify iddl:create(xs:QName("t:idx")) return $c }
  catch * { $err:code || ": " || $err:description },
  try { copy $c := <x/> modify icddl:activate(xs:QName("t:ic")) return $c }
  catch * { $err:code || ": " || $err:description },
  try { copy $c := <x/> modify doc:remove("https://zorba-processor.github.io/zorba/tests/transform-targets/doc.xml") return $c }
  catch * { $err:code || ": " || $err:description }), "&#10;")
