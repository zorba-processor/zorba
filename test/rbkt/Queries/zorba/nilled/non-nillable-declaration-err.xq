import schema namespace t = "https://zorba-processor.github.io/zorba/test/nilled" at "nilled.xsd";

(: xsi:nil true is not allowed against a non-nillable declaration :)
validate { <t:s xsi:nil="true"/> }
