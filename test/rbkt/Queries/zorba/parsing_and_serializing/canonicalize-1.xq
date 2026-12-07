import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";

let $xml := "<x b='1' a='2'/>"
return x:canonicalize($xml)
