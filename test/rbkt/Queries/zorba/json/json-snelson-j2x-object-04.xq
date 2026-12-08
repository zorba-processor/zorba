import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json :=
  {
    "key1": [ 1 ],
    "key2": "value"
  }
return jx:json-to-xml( $json )

(: vim:se et sw=2 ts=2: :)
