import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";

import module namespace ns = "http://example.org/datamodule/" at "collections.xqdata";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:test() {
  (ddl:create($ns:http),ddl:create($ns:http));
};

local:test()
