import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-type-content"
  at "val-type-content.xsd";

(: An element of a simple type has no child elements :)
validate type xs:integer { <e><c/></e> }
