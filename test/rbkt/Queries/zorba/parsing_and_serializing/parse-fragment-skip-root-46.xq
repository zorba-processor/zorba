import module namespace z = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

z:parse("<?xml version='1.0' encoding='UTF-8'?>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text
<level1/>
level0 text",
<opt:options>
  <opt:parse-external-parsed-entity/>
</opt:options> 
)
