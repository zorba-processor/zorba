import module namespace refl = "https://zorba-processor.github.io/zorba/modules/reflection";

declare variable $s :=
'module namespace math = "http://example.org/math-functions";
 declare variable $math:pi := 3.14;';

refl:eval($s)
