import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare variable $col := xs:QName("myCollection");

declare %ann:sequential function local:test3()
{
  ddl:create($col, (<a/>, <b/>, <c/>, <d/>));

  for $i in (1,2,3)
  for $item in dml:collection($col)
  return
    {
      dml:delete($item);
    }

  fn:empty(dml:collection($col))
};


local:test3()
