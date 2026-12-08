import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";
import module namespace ns = "http://example.org/datamodule/" at "../collections.xqdata";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:test()
{
  ddl:create(xs:QName("ns:test1"));
  dml:insert-last(xs:QName("ns:test1"), <a/>);
  dml:insert-last(xs:QName("ns:test1"), <b/>);
  dml:insert-last(xs:QName("ns:test1"), <c/>);
  dml:insert-after(xs:QName("ns:test1"), dml:collection(xs:QName("ns:test1"))[2], <z/>);
  exit returning dml:collection(xs:QName("ns:test1"));
};

local:test()
