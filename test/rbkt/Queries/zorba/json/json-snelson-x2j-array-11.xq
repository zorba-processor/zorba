import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $xml :=
  <json type="array">
    <item type="boolean"><foo/></item>
  </json>
return jx:xml-to-json( $xml )

(: vim:set et sw=2 ts=2: :)
