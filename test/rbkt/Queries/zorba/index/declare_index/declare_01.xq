import module namespace decl = "http://www.test.com/" at "declare_01.xqlib";

import module namespace init = "https://zorba-processor.github.io/zorba/modules/store/static-collections/initialization";

init:is-declared-index(xs:QName("decl:coll1_index"))
