import module namespace http = "http://www.zorba-xquery.com/modules/http-client";

import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";

let $mydoc := http:get-node("http://$HTTP_TEST_SERVER/http-test-data/http1.xml")[2]
return
  {
    doc:put("mydoc.xml", $mydoc); (: add the document with name mydoc.xml :)
    doc:document("mydoc.xml")
  }
