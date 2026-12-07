import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

let $xml := '<document xmlns:ns="http://test">
  <element1/>
  <element2>
    <ns:child>
      text
    </ns:child>
  </element2>
  <element3 xmlns:ns="http://test">
    <ns:child>
      content
    </ns:child>
  </element3>
  <element4/>
</document>'
return x:canonicalize($xml, <opt:options><opt:remove-redundant-ns/></opt:options>)
