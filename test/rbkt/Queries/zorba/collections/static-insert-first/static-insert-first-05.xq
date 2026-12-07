import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";
import module namespace ns = "http://example.org/datamodule/" at "../collections.xqdata";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:create() {
  ddl:create(xs:QName("ns:test1"));
  exit returning ddl:is-available-collection(xs:QName("ns:test1"));
};

declare %ann:sequential function local:insert() {
  dml:insert-first(xs:QName("ns:test1"), for $i in 1 to 10 return <a> { $i } </a>);
  exit returning dml:collection(xs:QName("ns:test1"));
};


declare variable $x := 0;

$x := local:create();

if (fn:not($x)) then
  fn:false()
else 
  local:insert()
