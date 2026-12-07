import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json := { "k1" : [ { "k2" : "v2" }, null ] }
return jx:json-to-xml( $json )

(: vim:se et sw=2 ts=2: :)
