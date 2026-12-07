(:
  Check that index domain expr does not produce any atomic items
:)


import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace index_ddl = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";

import module namespace idx = "http://www.w3.org/TestModules/idx" at
                              "error_module3.xqlib";

ddl:create(xs:QName("idx:auctions"));

index_ddl:create(xs:QName("idx:foo"));
index_ddl:delete(xs:QName("idx:foo"));
