(: Without the for-serialization-only option, a caller can read $g after
 : execution: $g is materialized at every optimization level. :)
declare variable $g := (1 to 5) ! (. * 2);

for $x in $g
where $x gt 4
return $x
