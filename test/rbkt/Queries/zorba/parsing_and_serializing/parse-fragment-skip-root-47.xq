import module namespace z = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

z:parse("<root>
  <test/>
  <test/>
  </bad>
</root>
",
  <opt:options>
    <opt:parse-external-parsed-entity opt:skip-root-nodes="0"/>
  </opt:options>
)
