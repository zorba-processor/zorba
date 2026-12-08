(: doc:remove in the modify clause removes a document from the store. :)
import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";
doc:put("https://zorba-processor.github.io/zorba/tests/transform-targets/doc.xml", document { <a/> });
copy $c := <x/>
modify doc:remove("https://zorba-processor.github.io/zorba/tests/transform-targets/doc.xml")
return $c
