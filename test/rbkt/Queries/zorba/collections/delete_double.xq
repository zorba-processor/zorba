import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

ddl:create(xs:QName("ddl:coll"),(<a/>,<b/>));
(
ddl:delete(xs:QName("ddl:coll")),
ddl:delete(xs:QName("ddl:coll"))
);

"OK"
