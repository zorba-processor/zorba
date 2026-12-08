import module namespace uri = "https://zorba-processor.github.io/zorba/modules/uri";

let $wrong-opaque-json := 
   {
     "scheme" : "http",
     "opaque-part" : "myfile.xml",
     "path" : "d:/a/b/c"
   }

return uri:serialize($wrong-opaque-json)
