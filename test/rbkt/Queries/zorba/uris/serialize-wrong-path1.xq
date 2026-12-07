import module namespace uri = "https://zorba-processor.github.io/zorba/modules/uri";

let $wrong-path-json := 
   {
     "scheme" : "file",
     "path" : "d:/a/b/c"
   }

return uri:serialize($wrong-path-json)
