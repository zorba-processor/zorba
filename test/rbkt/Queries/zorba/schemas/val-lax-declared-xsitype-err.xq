import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-lax-declared"
  at "val-lax-declared.xsd";

(: An xsi:type on a declared element must derive from the declared type in lax validation too :)
validate lax { <t:k xmlns:xs="http://www.w3.org/2001/XMLSchema" xsi:type="xs:integer"/> }
