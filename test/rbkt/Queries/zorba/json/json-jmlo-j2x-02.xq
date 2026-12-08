(: Multi-level JsonML (object form) :)

import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json :=
  {
    "tagName" : "ul",
    "childNodes" : [
      { "tagName" : "li", "childNodes" : [ "list item 1" ] },
      { "tagName" : "li", "childNodes" : [ "list item 2" ] }
    ]
  }
let $options := { "json-format" : "JsonML-object" }
return jx:json-to-xml( $json, $options )

(: vim:set et sw=2 ts=2: :)
