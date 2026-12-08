import schema namespace t = "https://zorba-processor.github.io/zorba/test/nilled" at "nilled.xsd";

(: Not nilled: a non-nillable declaration, and lax validation without a declaration :)
(
  nilled(validate { <t:s/> }),
  nilled((validate { <t:p><t:c>1</t:c><t:d>2</t:d></t:p> })/t:d),
  nilled(validate lax { <u xsi:nil="true"/> })
)
