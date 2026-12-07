import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";

import module namespace ns = "http://www.example.com/example" at "../collection_001.xqdata";

ddl:create(xs:QName("ns:collection"));

dml:insert(xs:QName("ns:collection"), (<a/>, <b/>, <c/>));

variable $old := ref:reference(dml:collection(xs:QName("ns:collection"))[2]);

dml:edit(dml:collection(xs:QName("ns:collection"))[2], <d/>);

variable $new := ref:reference(dml:collection(xs:QName("ns:collection"))[2]);

$old eq $new
