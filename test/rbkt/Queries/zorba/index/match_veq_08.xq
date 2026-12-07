import module namespace db28 = 
  "http://zorba-tests.example.org/collections" at "match_veq_08.xqlib";

import module namespace dml = 
  "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";

import module namespace ddl = 
  "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";

import module namespace iddl = 
  "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";


ddl:create(xs:QName("db28:faqs"));

iddl:create(xs:QName("db28:question-id-idx"));


for $obj in dml:collection(xs:QName("db28:faqs"))
where $obj("question_id") eq "4419499"
return $obj
