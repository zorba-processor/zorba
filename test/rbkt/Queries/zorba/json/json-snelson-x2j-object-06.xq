import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $xml :=
  <json type="object">
    <pair name="a" type="string">
      <p><b>hello</b>, world!</p>
    </pair>
  </json>
return jx:xml-to-json( $xml )

(: vim:set et sw=2 ts=2: :)
