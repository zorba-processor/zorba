import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";

import module namespace b = "https://zorba-processor.github.io/zorba/modules/base64";

(: make sure the returned string is streamable and can be consumed twice, i.e. is seekable :)
let $x := fetch:content-binary(fn:resolve-uri("iso-8859-1.txt"))
return (string-length(xs:string($x)), $x)

