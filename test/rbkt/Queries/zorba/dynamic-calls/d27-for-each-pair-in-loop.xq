(: fn:for-each-pair with constant inputs stays in the loop. :)
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:assignable variable $g := 0;
declare %an:sequential function local:bump() { $g := $g + 1; $g };
declare %an:sequential function local:bump1($x) { $g := $g + 1; $g };
declare %an:nondeterministic function local:g() { $g };
declare variable $f := local:bump#0;
declare variable $f1 := local:bump1#1;
declare %an:sequential function local:two($a, $b) { $g := $g + 1; $g };
for $i in 1 to 2 return for-each-pair(1, 2, local:two#2)
