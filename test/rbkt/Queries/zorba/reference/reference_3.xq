import module namespace idd = "https://zorba-processor.github.io/zorba/reference" at "reference.xqlib";
import module namespace id = "https://zorba-processor.github.io/zorba/modules/reference";
import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";
import module namespace map = "https://zorba-processor.github.io/zorba/modules/unordered-maps";

variable $node:=<root>global</root>;
variable $x := <a>1</a>;
fn:put(<root>doc</root>,"doc");

map:create("bar", xs:QName("xs:integer"));
map:insert("bar", 1, id:reference($x));



<result>
<out-of-module-global>{id:dereference(id:reference($idd:node))}</out-of-module-global>
<put-doc>{id:dereference(id:reference(doc:document("doc")))}</put-doc>
<in-scope>{id:dereference(id:reference($node))}</in-scope>

<temporary-variable-out-of-scope>{id:dereference(id:reference(<root>temp</root>))}</temporary-variable-out-of-scope>
<temporary-variable-in-scope>{
for $i in (1 to 3)
let $temp:=<root>{$i}</root>
where string($temp) = string($i)   
let $ref:=id:reference($temp)
return
id:dereference($ref)
}</temporary-variable-in-scope>
<temporary-variable-in-scope>{variable $temp:=<root>temp</root>; id:dereference(id:reference($temp))}</temporary-variable-in-scope>
<in-map>
{id:dereference(map:get("bar", 1))}
</in-map>
</result>
