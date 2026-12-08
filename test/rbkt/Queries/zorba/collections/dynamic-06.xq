import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

ddl:create(xs:QName("ddl:test2"),(<center1/>,<oldlast/>));

dml:insert-first(xs:QName("ddl:test2"), (<c1/>,<c2/>));

dml:truncate(xs:QName("ddl:test2"));

count(dml:collection(xs:QName("ddl:test2")))
