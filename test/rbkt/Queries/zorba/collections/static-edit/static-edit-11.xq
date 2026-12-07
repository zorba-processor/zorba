import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";

import module namespace ns = "http://www.example.com/example" at "../collection_001.xqdata";

ddl:create(xs:QName("ns:collection-objects"));

dml:insert(xs:QName("ns:collection-objects"), { "foo" : "bar" });

dml:edit(dml:collection(xs:QName("ns:collection-objects")), { "bar" : "foo" });

dml:collection(xs:QName("ns:collection-objects"))
