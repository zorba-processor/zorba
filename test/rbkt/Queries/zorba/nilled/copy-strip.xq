import schema namespace t = "https://zorba-processor.github.io/zorba/test/nilled" at "nilled.xsd";
declare construction strip;

(: A copy that strips the type annotation is not nilled :)
nilled(<w>{ validate { <t:n xsi:nil="true"/> } }</w>/t:n)
