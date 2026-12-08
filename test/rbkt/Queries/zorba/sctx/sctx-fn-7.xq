import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";

for $x in sctx:function-names()
order by fn:namespace-uri-from-QName($x), fn:local-name-from-QName($x)
return $x
