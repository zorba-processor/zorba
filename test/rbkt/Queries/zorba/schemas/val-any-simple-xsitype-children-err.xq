import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-lax-declared"
  at "val-lax-declared.xsd";

(: An element with a simple xsi:type has no element children, also when its declaration has no type :)
validate { <t:u xmlns:xs="http://www.w3.org/2001/XMLSchema" xsi:type="xs:integer"><t:n>1</t:n></t:u> }
