(:
  Test x:parse() with streamable input
:)

import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";
import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";

let $xmlcontents := fetch:content(fn:resolve-uri("streamable.xml"))
let $contents := x:parse(
      $xmlcontents,
      <opt:options>
          <opt:parse-external-parsed-entity opt:skip-root-nodes="0" />
      </opt:options>)
for $article at $pos in $contents
return <ret>{ $article }</ret>
