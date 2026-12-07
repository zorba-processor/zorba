import module namespace string = "https://zorba-processor.github.io/zorba/modules/string";
import module namespace math = "https://zorba-processor.github.io/zorba/modules/math";
import module namespace seq = "https://zorba-processor.github.io/zorba/modules/sequence";
import module namespace ft = "https://zorba-processor.github.io/zorba/modules/full-text";

(
  <split>{ string:split("a,b,,c", ",") ! concat("[", ., "]") }</split>,
  <roman>{ math:roman(2026) }</roman>,
  <union>{ seq:value-union((1, 2, 3), (2, 3, 4)) }</union>,
  <stem>{ ft:stem("running", xs:language("en")) }</stem>
)
