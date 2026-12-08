import module namespace refl = "https://zorba-processor.github.io/zorba/modules/reflection";

declare context item := <doc><a/></doc>;

declare variable $x := <b/>;

refl:eval("
declare context item := <doc><a/><a/></doc>;
declare variable $y := <c/>;
(./a, $x, $y)
")
