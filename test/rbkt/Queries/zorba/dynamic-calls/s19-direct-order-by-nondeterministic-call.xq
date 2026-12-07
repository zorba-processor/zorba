(: An order by key with a direct nondeterministic call after a let with a direct sequential call reads the state of its iteration. :)
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:assignable variable $g := 0;
declare %an:sequential function local:bump() { $g := $g + 1; $g };
declare %an:sequential function local:bump1($x) { $g := $g + 1; $g };
declare %an:nondeterministic function local:g() { $g };
declare variable $f := local:bump#0;
declare variable $f1 := local:bump1#1;
for $i in 1 to 3 let $b := local:bump() order by local:g() descending return ($i, $b)
