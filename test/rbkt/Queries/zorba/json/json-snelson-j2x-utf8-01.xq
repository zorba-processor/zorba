(: Try parsing a UTF-8 value :)

import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json := { "mdash" : "–" }
return jx:json-to-xml( $json )
