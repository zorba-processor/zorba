import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";

for $var in sctx:in-scope-variables()
order by xs:string($var)
return $var
