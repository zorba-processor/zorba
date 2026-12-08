import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json := [ 1, { "foo" : "bar" } ]
return jx:json-to-xml( $json )

(: vim:se et sw=2 ts=2: :)
