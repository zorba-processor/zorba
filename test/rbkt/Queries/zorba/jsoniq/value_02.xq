import module namespace refl = "https://zorba-processor.github.io/zorba/modules/reflection";

let $x := refl:eval("for $i in 1 to 10 return { 'foo' : 'bar' || $i }")
return $x("foo")
