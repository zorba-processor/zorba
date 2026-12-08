import module namespace z = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options"; 

z:parse("<?xml version='1.0' encoding='UTF-8'?>
<level1>
  <level2>
    <level3>
      <level4>level4 text</level4>
      level3 end
    </level3>
  </level2>
</level1>",
  <opt:options>
    <opt:parse-external-parsed-entity opt:skip-root-nodes="3"/>
  </opt:options>
)
