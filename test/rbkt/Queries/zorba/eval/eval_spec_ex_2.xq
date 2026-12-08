
import module namespace util = "https://zorba-processor.github.io/zorba/modules/reflection";

declare variable $x := 41;

util:eval(concat ("$x", "+", "1"))
