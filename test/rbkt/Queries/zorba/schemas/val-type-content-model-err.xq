import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-type-content"
  at "val-type-content.xsd";

(: The required child t:n is missing :)
validate type t:WithInt { <w/> }
