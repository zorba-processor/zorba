import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare variable $col := xs:QName("myCollection");

declare %ann:sequential function local:test3()
{
  ddl:create($col, (<a></a>,<b></b>));

  for $x in dml:collection($col)
  return
    {
      dml:insert-last($col, <c></c>);
    }

  dml:collection($col)
};

local:test3()

