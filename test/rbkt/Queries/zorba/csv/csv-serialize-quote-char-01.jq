import module namespace csv = "https://zorba-processor.github.io/zorba/modules/json-csv";

let $values := (
  { "field" : "embedded , comma" }
)
let $options := { "quote-char" : "'" }
return string-join( csv:serialize( $values, $options ), "" )

(: vim:set syntax=xquery et sw=2 ts=2: :)
