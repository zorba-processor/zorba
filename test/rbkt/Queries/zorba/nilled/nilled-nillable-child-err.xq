import schema namespace t = "https://zorba-processor.github.io/zorba/test/nilled" at "nilled.xsd";

(: A nilled element has no element children, a nillable one included :)
validate { <t:pn xsi:nil="true"><t:c/></t:pn> }
