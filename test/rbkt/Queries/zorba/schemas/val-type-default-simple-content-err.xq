import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-type-content"
  at "val-type-content.xsd";

(: The declaration of t:d does not apply: the empty content is not an xs:integer :)
validate type t:IntWithUnit { <t:d unit="m"/> }
