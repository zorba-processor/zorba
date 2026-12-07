import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";
import module namespace index_ddl = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";
import module namespace index_dml = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/dml";
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";

import module namespace ns = "http://www.example.com/example" at "../collection_001.xqdata";

ddl:create(xs:QName("ns:collection"));

dml:insert(xs:QName("ns:collection"), <a/>);

variable $old := <b/>;

dml:edit(dml:collection(xs:QName("ns:collection")), $old);

$old
