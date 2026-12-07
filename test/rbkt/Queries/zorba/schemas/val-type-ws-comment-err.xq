import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-type-content"
  at "val-type-content.xsd";

(: The whitespace facet applies to the text around the comment as one value :)
validate type xs:integer { <e>4 <!--c--> 2</e> }
