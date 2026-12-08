import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json := { "a" : 1 }
let $options := { "prefix" : "foo:bar" } (: invalid NCName :)
return jx:json-to-xml( $json, $options )

(: vim:set et sw=2 ts=2: :)
