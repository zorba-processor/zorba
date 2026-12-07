import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $xml :=
  <json type="object">
    <!-- This should be ignored -->
    <pair name="a" type="number">1</pair>
    <!-- This should be ignored -->
  </json>
return jx:xml-to-json( $xml )

(: vim:set et sw=2 ts=2: :)
