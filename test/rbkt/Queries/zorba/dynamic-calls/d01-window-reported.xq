(: The call in the return clause runs once per window; the input is read before any of them. :)
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:assignable variable $g := 0;
declare %an:sequential function local:bump() { $g := $g + 1; $g };
declare %an:sequential function local:bump1($x) { $g := $g + 1; $g };
declare %an:nondeterministic function local:g() { $g };
declare variable $f := local:bump#0;
declare variable $f1 := local:bump1#1;
for sliding window $w in (for $i in 1 to 3 return $i * 10 + local:g())
  start when true only end when true
return ($f(), $w)
