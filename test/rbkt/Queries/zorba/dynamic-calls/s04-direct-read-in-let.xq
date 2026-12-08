(: A read in an earlier let of a loop with a direct call: each tuple reads the state of its iteration (as d41). :)
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:assignable variable $g := 0;
declare %an:sequential function local:bump() { $g := $g + 1; $g };
declare %an:sequential function local:bump1($x) { $g := $g + 1; $g };
declare %an:nondeterministic function local:g() { $g };
declare variable $f := local:bump#0;
declare variable $f1 := local:bump1#1;
for $i in 1 to 3 let $a := $g + 1 let $b := local:bump() return ($a, $b)
