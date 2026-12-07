import module namespace refl = "https://zorba-processor.github.io/zorba/modules/reflection";

(refl:eval("declare variable $x := 1; $x")) + $x
