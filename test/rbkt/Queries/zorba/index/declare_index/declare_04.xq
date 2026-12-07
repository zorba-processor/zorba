import module namespace decl = "http://www.test.com/" at "declare_04.xqlib";

import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";

ddl:is-declared-index(xs:QName("decl:coll1_index"))
