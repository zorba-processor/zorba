import schema namespace t = "https://zorba-processor.github.io/zorba/test/nilled" at "nilled.xsd";

(: Lax validation of a declared element applies the same rule :)
validate lax { <t:pn xsi:nil="true"><t:c/></t:pn> }
