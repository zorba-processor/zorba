import module namespace uri = "https://zorba-processor.github.io/zorba/modules/uri";

let $wrong-opaque-noscheme-json := 
   {
     "opaque-part" : "myfile.xml"
   }

return uri:serialize($wrong-opaque-noscheme-json)
