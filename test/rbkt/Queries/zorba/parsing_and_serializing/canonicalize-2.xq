import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
 
let $xml := "aaaa"
return x:canonicalize($xml)
