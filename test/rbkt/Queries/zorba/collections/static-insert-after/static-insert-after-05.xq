import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";

import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

ddl:create(xs:QName("ddl:test2"), (<center1/>,<center2/>));

dml:insert-after(xs:QName("ddl:test2"),
                dml:collection(xs:QName("ddl:test2"))[2],
                (<c1/>,<c2/>));
