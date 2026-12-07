import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";

import module namespace ns = "http://www.example.com/example" at "../collection_001.xqdata";

dml:insert-first(xs:QName("ns:collection22"), <a/>);
