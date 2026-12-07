import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json := [ { "key1" : "value1" }, { "key2" : "value2" } ]
return jx:json-to-xml( $json )

(: vim:set et sw=2 ts=2: :)
