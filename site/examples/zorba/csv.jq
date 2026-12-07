import module namespace csv = "https://zorba-processor.github.io/zorba/modules/json-csv";

let $text := "sku,qty
A1,2
B7,1"
return [ csv:parse($text) ]
