import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:test()
{
  ddl:create(xs:QName("local:coll"));
  dml:insert-last(xs:QName("local:coll"), { "foo" : "bar" });
  ref:dereference(ref:reference(dml:collection(xs:QName("local:coll"))))
};

local:test()
