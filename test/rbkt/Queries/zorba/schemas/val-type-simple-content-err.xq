import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-type-content"
  at "val-type-content.xsd";

(: The simple content is not an xs:integer :)
validate type t:IntWithUnit { <e unit="m">abc</e> }
