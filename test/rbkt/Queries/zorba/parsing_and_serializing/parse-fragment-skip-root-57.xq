import module namespace parse-xml = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";
import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";

variable $xmlcontents := fetch:content(resolve-uri("bad.xml"));

let $contents := parse-xml:parse(
      $xmlcontents,
      <opt:options>
        <opt:parse-external-parsed-entity opt:skip-root-nodes="1"/>
      </opt:options>)

return $contents
