import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $xml :=
  <ul>
    <li>list item 1</li>
    <li>list item 2</li>
  </ul>
let $options := { "json-format" : "JsonML-object" }
return jx:xml-to-json( $xml, $options )

(: vim:set et sw=2 ts=2: :)
