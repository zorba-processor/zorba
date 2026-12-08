(: fn:exists calls ref:reference although its result type has exactly one item. :)
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";
let $n := <a/> return (exists(ref:reference($n)), ref:has-reference($n))
