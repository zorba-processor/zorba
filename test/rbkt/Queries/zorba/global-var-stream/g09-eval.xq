(: eval can read $g by name: $g is materialized. :)
import module namespace refl = "https://zorba-processor.github.io/zorba/modules/reflection";

declare variable $g := (1, 2);

for $x in $g
return refl:eval("fn:count($g)")
