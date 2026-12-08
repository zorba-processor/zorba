(: The same with allowing empty. :)
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:assignable variable $g := 0;
declare %an:sequential function local:bump() { $g := $g + 1; $g };
declare %an:sequential function local:bump1($x) { $g := $g + 1; $g };
declare %an:nondeterministic function local:g() { $g };
declare variable $f := local:bump#0;
declare variable $f1 := local:bump1#1;
declare %an:sequential function local:e() as empty-sequence() { $g := $g + 1; () };
declare variable $t as function() as empty-sequence() := local:e#0;
(for $x allowing empty in $t() return 1, $g)
