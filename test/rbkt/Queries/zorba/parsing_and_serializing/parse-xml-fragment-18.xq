import module namespace z = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

z:parse("<root><a id='0'/></root></test>",
  <opt:options>
    <opt:parse-external-parsed-entity/>
  </opt:options>
)
