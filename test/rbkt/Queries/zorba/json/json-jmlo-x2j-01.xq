import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $xml := <li>list item</li>
let $options := { "json-format" : "JsonML-object" }
return jx:xml-to-json( $xml, $options )

(: vim:set et sw=2 ts=2: :)
