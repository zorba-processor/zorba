import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-type-content"
  at "val-type-content.xsd";

(: The element t:w declares a complex type; the value is still checked as xs:integer :)
validate type xs:integer { <t:w>abc</t:w> }
