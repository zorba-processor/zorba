import module namespace db28 = "http://zorba-tests.example.org/collections" at "match_vrange_06.xqlib";

import module namespace ddl =
  "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";

import module namespace dml =
  "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";

import module namespace iddl = 
  "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";


ddl:create(xs:QName("db28:foo"));

iddl:create(xs:QName("db28:foo__id_"));

iddl:create(xs:QName("db28:street"));

for $i in dml:collection(xs:QName("db28:foo"))
where $i("properties")("STREET") eq "Sheridan"
return $i

