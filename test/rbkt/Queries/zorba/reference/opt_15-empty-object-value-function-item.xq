(: An object constructor evaluates a value of the empty sequence type that calls a function item. :)
import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

(: Its result type is the empty sequence; it gives the node a reference. Recursive, so it is not inlined. :)
declare %an:nondeterministic function local:mark($n as node(), $k as xs:integer) as empty-sequence()
{
  if ($k gt 0)
  then local:mark($n, $k - 1)
  else if (string-length(ref:reference($n)) gt 0) then () else ()
};

let $n := <a/>
let $f := local:mark#2
return ({ "a" : $f($n, 1) }("a") instance of js:null, ref:has-reference($n))
