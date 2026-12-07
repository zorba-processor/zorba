import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json := { "args" : [ "<div><span>foo:</span> parse</div>" ] }
let $options := { "json-format" : "JsonML-array" }
return jx:json-to-xml( $json, $options )

(: vim:set et sw=2 ts=2: :)
