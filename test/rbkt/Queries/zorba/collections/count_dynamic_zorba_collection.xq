import module namespace ddl =
    "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml =
    "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

declare variable $coll := xs:QName("collection");

ddl:create($coll);

fn:count(dml:collection($coll))
