import module namespace parse-xml = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "https://zorba-processor.github.io/zorba/modules/xml-options";
import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";
import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare namespace ext = "https://zorba-processor.github.io/zorba/extensions";

declare variable $coll := xs:QName("ddl:coll1");

declare %an:sequential function local:test-sequential($pos)
{
  if ($pos eq 1)
  then dml:insert-last($coll, <d>{$pos}</d>);
  else ();
};
 
ddl:create($coll);
dml:insert-last($coll, (<a/>,<c/>,<b/>));

(# ext:no-materialization #)
{
  for $w at $pos in dml:collection($coll)
  return
  {
    local:test-sequential($pos);
    $w
  }
}
