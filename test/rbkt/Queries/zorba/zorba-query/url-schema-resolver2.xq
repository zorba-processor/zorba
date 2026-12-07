import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

import module namespace ddl =
    "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/w3c/ddl";
import module namespace dml =
    "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/w3c/dml";

declare namespace resolver = 'https://zorba-processor.github.io/zorba/modules/zorba-query/url-resolver';
declare namespace op = "https://zorba-processor.github.io/zorba/options/features";
declare namespace f = "https://zorba-processor.github.io/zorba/features";

declare function resolver:url-resolver($namespace as xs:string, $entity as xs:string) {
  if ($entity = 'schema')
  then
    dml:collection("https://zorba-processor.github.io/zorba/modules/zorba-query")//xs:schema[@targetNamespace=$namespace]
  else
    ()
};

declare variable $coll := "https://zorba-processor.github.io/zorba/modules/zorba-query";
declare variable $schema := doc("test.xsd");
ddl:create($coll);

dml:apply-insert-nodes-first($coll, $schema);
variable $query-key := zq:prepare-main-module(
  "import schema namespace test = 'http://test'; validate {<test:test><test:subtest>a</test:subtest><test:subtest2>a</test:subtest2></test:test>}",
  resolver:url-resolver#2, ());
zq:evaluate($query-key)
