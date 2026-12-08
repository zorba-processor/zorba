(: fn:head over a let whose return calls a function with a loop stops early at every level, also when the optimizer removes the let. :)
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:assignable variable $g := 0;
declare %an:sequential function local:bump() { $g := $g + 1; $g };
declare %an:sequential function local:bump1($x) { $g := $g + 1; $g };
declare %an:nondeterministic function local:g() { $g };
declare variable $f := local:bump#0;
declare variable $f1 := local:bump1#1;
declare %an:sequential function local:take($n) { for $i in 1 to $n return local:bump() };
(head(let $n := 3 return local:take($n)), $g)
