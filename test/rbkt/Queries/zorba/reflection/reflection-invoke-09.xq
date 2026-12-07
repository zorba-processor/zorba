import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reflection";

for $f in (xs:QName("fn:max"), xs:QName("fn:min"))
return ref:invoke($f, (1, 2, 3))
