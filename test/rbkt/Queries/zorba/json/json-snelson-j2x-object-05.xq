import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json := { "a" : null }
return jx:json-to-xml( $json )

(: vim:set et sw=2 ts=2: :)
