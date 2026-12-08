import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-type-content"
  at "val-type-content.xsd";

(: The same value is rejected through the global element t:i :)
validate strict { <t:i>abc</t:i> }
