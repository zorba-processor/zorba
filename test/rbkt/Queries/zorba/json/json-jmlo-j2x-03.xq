(: JsonML (object form) with attributes :)

import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json :=
  {
    "tagName" : "file",
    "dir" : "/tmp",
    "name" : "foo",
    "size" : 1234,
    "modified" : "2006-12-31T23:59"
  }
let $options := { "json-format" : "JsonML-object" }
return jx:json-to-xml( $json, $options )

(: vim:set et sw=2 ts=2: :)
