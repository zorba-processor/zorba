import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";
import module namespace index_ddl = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";
import module namespace index_dml = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/dml";

import module namespace keys-lib = "http://www.example.com/" at "keys_mod.xqlib";

ddl:create(xs:QName("keys-lib:foo"));
index_ddl:create(xs:QName("keys-lib:FooIdx2"));

for $i in 1 to 10
return
  dml:insert(xs:QName("keys-lib:foo"),
    <foo id="{$i}"/>
  );

let $keys := index_dml:keys(xs:QName("keys-lib:FooIdx2"))
return
  <keys>{
    $keys
  }</keys>

