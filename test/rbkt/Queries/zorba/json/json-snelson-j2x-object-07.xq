import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json :=
  {
    "a" : {
      "b" : [ { "c" : null } ]
    },
    "d" : null
  }
return jx:json-to-xml( $json )

(: vim:set et sw=2 ts=2: :)
