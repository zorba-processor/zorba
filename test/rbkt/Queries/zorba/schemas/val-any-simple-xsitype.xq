import schema namespace t = "https://zorba-processor.github.io/zorba/test/val-lax-declared"
  at "val-lax-declared.xsd";

(: A simple xsi:type on an element declared without a type gives its type annotation and typed value :)
let $u := validate { <t:u xmlns:xs="http://www.w3.org/2001/XMLSchema" xsi:type="xs:integer">12</t:u> }
return ($u instance of element(*, xs:integer), data($u) instance of xs:integer)
