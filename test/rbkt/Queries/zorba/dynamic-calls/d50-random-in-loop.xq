(: A nondeterministic function called through a function item runs per iteration: p = 2^-127 to see one value by chance. :)
import module namespace r = "https://zorba-processor.github.io/zorba/modules/random";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:nondeterministic function local:draw() { r:random() };
declare variable $r := local:draw#0;
count(distinct-values(for $i in 1 to 128 return $r() mod 2)) eq 2
