(: Invalid (wrong use in FLWOR) :)

import module namespace util = "https://zorba-processor.github.io/zorba/modules/reflection";

let $x := 42 return util:eval("$x")
