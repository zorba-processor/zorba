(: A let clause evaluates its domain although its variable is not used. :)
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";
let $n := <a/>
return (let $x := ref:reference($n) return ref:has-reference($n))
