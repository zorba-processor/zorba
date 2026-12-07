import module namespace uri = "https://zorba-processor.github.io/zorba/modules/uri";

let $xml-uri-test := fn:doc("uri-source.xml")//uri-element

for $uri in $xml-uri-test
let $parsed-uri := uri:parse($uri)
return concat(uri:serialize($parsed-uri), "
")

