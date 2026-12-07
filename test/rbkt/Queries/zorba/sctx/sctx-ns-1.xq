(: 
 :  Check that all default statically known namespaces are present 
 :)

import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";

let $namespaces := sctx:statically-known-namespaces()
return (
  $namespaces = "fn",
  $namespaces = "xml",
  $namespaces = "xs",
  $namespaces = "xsi",
  $namespaces = "local",
  $namespaces = "sctx"
)
