(: doc:put in the modify clause adds a document to the store. :)
import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";
copy $c := <x/>
modify doc:put("https://zorba-processor.github.io/zorba/tests/transform-targets/doc.xml", document { <a/> })
return $c
