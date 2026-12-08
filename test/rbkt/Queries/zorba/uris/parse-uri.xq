import module namespace uri = "https://zorba-processor.github.io/zorba/modules/uri";

let $xml-uri-test := fn:doc("uri-source.xml")//uri-element/text()

for $uri in $xml-uri-test
return uri:parse($uri)
