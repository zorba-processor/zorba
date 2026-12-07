import module namespace z = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options"; 

z:parse("<?xml version='1.0' encoding='UTF-8'?>
<root>Jani0<from1>Jani1</from1></root>", 
  <opt:options>
    <opt:parse-external-parsed-entity opt:skip-root-nodes="2"/>
  </opt:options>
)
