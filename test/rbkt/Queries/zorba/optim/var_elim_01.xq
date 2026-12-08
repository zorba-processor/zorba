
import module namespace file = "http://expath.org/ns/file";
import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

let $xml-frags1 := x:parse(file:read-text("levels.xml"),
<opt:options>
<opt:parse-external-parsed-entity/>
</opt:options>)

let $xml-frags2 := <a></a>

return $xml-frags2
