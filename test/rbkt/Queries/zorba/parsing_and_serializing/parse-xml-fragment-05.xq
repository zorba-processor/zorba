import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

x:parse("<?xml version='1.0' encoding='UTF-8'?><a/>", 
  <opt:options>
    <opt:parse-external-parsed-entity/>
  </opt:options>
)

