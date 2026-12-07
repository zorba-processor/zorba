(: The same, with the call inside a function that is not declared sequential.
   The calls depend on the tuple and on a function item, so that the optimizer keeps them in the loops. :)
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:assignable variable $g := 0;
declare %an:sequential function local:bump($x) { $g := $g + 1; $g };
declare %an:nondeterministic function local:g($i) { $g };
declare variable $read := local:g#1;
declare variable $f := local:bump#1;
declare function local:call($h, $y) { $h($y) };
for sliding window $w in (for $i in 1 to 3 return $i * 10 + $read($i))
  start when true
  only end when true
return (local:call($f, $w), $w)
