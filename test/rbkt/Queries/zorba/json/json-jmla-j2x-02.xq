(: Multi-level JsonML :)

import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json :=
  [ "ul",
    [ "li", "list item 1" ],
    [ "li", "list item 2" ]
  ]
let $options := { "json-format" : "JsonML-array" }
return jx:json-to-xml( $json, $options )

(: vim:set et sw=2 ts=2: :)
