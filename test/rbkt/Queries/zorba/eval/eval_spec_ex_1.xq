
import module namespace util = "https://zorba-processor.github.io/zorba/modules/reflection";

let $x := 10
return util:eval("declare variable $x := 11; $x + 1")
