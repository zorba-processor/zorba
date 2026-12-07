import schema namespace t = "https://zorba-processor.github.io/zorba/test/nilled" at "nilled.xsd";

(: A nilled element has no text children :)
validate { <t:m xsi:nil="true">x</t:m> }
