(: A let holding an eval that can have a side effect is not eliminated, even if the variable is not used. :)
import module namespace r = "https://zorba-processor.github.io/zorba/modules/reflection";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare variable $d := <a/>;
declare %an:sequential function local:add() { insert node <b/> into $d; };
declare variable $f := local:add#0;
let $x := r:eval("$f()") return count($d/b)
