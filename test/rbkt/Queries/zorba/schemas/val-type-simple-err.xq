import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-type-content"
  at "val-type-content.xsd";

(: The value is not a t:IntT :)
validate type t:IntT { <e>abc</e> }
