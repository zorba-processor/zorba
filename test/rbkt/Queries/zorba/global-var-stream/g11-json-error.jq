jsoniq version "1.0";
(: A parse error in the global is raised at every level. :)
declare namespace opt = "https://zorba-processor.github.io/zorba/options/optimizer";
declare option opt:enable "for-serialization-only";
declare variable $events := parse-json("{ \"a\" : 1 }
{ \"a\" : ", { "jsoniq-multiple-top-level-items" : true });

for $e in $events
return $e.a
