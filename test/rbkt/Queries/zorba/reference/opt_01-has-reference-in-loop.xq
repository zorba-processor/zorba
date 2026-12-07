(: ref:has-reference reads the reference that ref:reference gives the node; it is evaluated per tuple. :)
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";
declare variable $n := <a/>;
for $i in 1 to 2 return (ref:has-reference($n), string-length(ref:reference($n)) gt 0)
