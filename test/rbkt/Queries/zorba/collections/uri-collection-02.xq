import module namespace ddl =
    "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/w3c/ddl";
import module namespace dml =
    "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/w3c/dml";


declare variable $coll := "https://zorba-processor.github.io/zorba/collection";
declare variable $doc := doc("uri-collection.xml");    
ddl:create($coll);

dml:apply-insert-nodes-first($coll, $doc);

let $uricoll := uri-collection("")
return if( string($uricoll) != "" )
  then true()
  else false()
