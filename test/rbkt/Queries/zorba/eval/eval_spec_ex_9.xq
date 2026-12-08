(: Var Access :)

import module namespace util = "https://zorba-processor.github.io/zorba/modules/reflection";

let $x := "21" return util:eval(concat($x, " + xs:double ($x)"))
