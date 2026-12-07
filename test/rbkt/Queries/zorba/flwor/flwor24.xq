import module namespace parse-xml = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";
import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";

declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

declare variable $file external;

declare %an:sequential function local:test-sequential()
{  
};
 
variable $xmlcontents := fetch:content($file);

let $contents := parse-xml:parse(
      $xmlcontents,
      <opt:options>
        <opt:parse-external-parsed-entity opt:skip-root-nodes="1" />
      </opt:options>)

for $w at $pos in $contents
return
{
    local:test-sequential();
    $w
}