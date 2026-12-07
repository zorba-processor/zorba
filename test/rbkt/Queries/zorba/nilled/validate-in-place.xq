import module namespace schema = "https://zorba-processor.github.io/zorba/modules/schema";
import schema namespace t = "https://zorba-processor.github.io/zorba/test/nilled" at "nilled.xsd";
declare revalidation lax;

(: Validation in place sets the nilled property :)
variable $n := <t:n xsi:nil="true"/>;
schema:validate-in-place($n);
nilled($n)
