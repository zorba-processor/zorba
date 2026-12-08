import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reflection";

let $f := xs:QName("fn:tokenize")
return ref:invoke($f, "Str1,Str2,Str3", ",")
