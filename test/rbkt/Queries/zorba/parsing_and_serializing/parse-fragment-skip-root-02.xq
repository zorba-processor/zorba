import module namespace z = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options"; 

z:parse("<?xml version='1.0' encoding='UTF-8'?>
<root>
  <from1>Jani1</from1>
  <from2>Jani2</from2>
  <from3>Jani3</from3>
</root>", 
  <opt:options>
    <opt:parse-external-parsed-entity opt:skip-root-nodes="1"/>
  </opt:options>
)
