import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $xml :=
  <json type="array">
    <item type="number">1</item>
    <item type="number">2</item>
  </json>
return jx:xml-to-json( $xml )

(: vim:set et sw=2 ts=2: :)
