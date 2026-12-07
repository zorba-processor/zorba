import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";

fn:distinct-values(
  for $funcQname in sctx:function-names()
  order by fn:namespace-uri-from-QName($funcQname)
  return fn:namespace-uri-from-QName($funcQname)
)
