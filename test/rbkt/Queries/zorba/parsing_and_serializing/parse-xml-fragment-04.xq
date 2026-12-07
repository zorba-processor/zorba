import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

x:parse("
<from1>Jani</from1>
<from2>Jani</from2>
<from3>Jani</from3>
", 
  <opt:options>
    <opt:parse-external-parsed-entity/>
  </opt:options>
)
