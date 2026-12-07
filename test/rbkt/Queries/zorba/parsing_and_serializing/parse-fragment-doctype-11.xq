(: Quotes and brackets inside DTD comments do not end the DOCTYPE. :)
import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

x:parse(
"<!DOCTYPE a [<!-- it's ] here --><!ENTITY e 'y'>]><a>&amp;e;</a>",
<opt:options>
  <opt:parse-external-parsed-entity/>
</opt:options>
)
