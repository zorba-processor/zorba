import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";
declare namespace ns = "http://www.zorba-xquery.com/test";

declare %ann:sequential function local:test()
{
  ddl:create(xs:QName("ns:test2"));
  dml:insert-last(xs:QName("ns:test2"), <a/>);
  dml:insert-last(xs:QName("ns:test2"), <b/>);
  dml:insert-last(xs:QName("ns:test2"), (<c/>, <d/>, <e/>));
  (
    fn:count(dml:collection(xs:QName("ns:test2"), 3)),
    fn:count(dml:collection(xs:QName("ns:test2"), -1)),
    fn:count(dml:collection(xs:QName("ns:test2"), 100)),
    let $ref := ref:reference(dml:collection(xs:QName("ns:test2"))[3])
    return fn:count(dml:collection(xs:QName("ns:test2"), $ref, 0))
  )
};

local:test()
