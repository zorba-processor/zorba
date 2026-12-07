import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

x:parse("
test
",
  <opt:options>
    <opt:parse-external-parsed-entity/>
  </opt:options>
)
