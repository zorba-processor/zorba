(: The type of the declaration is checked at every level. :)
declare namespace opt = "http://zorba.io/options/optimizer";
declare option opt:enable "for-serialization-only";
declare variable $g as xs:integer+ := (1, "a");

for $x in $g
return $x
