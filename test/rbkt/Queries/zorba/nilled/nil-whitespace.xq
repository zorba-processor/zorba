import schema namespace t = "https://zorba-processor.github.io/zorba/test/nilled" at "nilled.xsd";

(: xsi:nil is an xs:boolean, so whitespace around its value is collapsed :)
(
  nilled(validate { <t:n xsi:nil=" true "/> }),
  nilled(validate { <t:n xsi:nil="&#9;1&#10;"/> })
)
