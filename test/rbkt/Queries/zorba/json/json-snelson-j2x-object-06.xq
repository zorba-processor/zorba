import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json :=
  {
    "x" : {
      "a" : [ 1 ],
      "b" : 2
    }
  }
return jx:json-to-xml( $json )

(: vim:set et sw=2 ts=2: :)
