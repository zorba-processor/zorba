(: dml:truncate in the modify clause targets a collection. :)
import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";
ddl:create(xs:QName("local:c"));
dml:insert-last(xs:QName("local:c"), <a/>);
copy $c := <x/>
modify dml:truncate(xs:QName("local:c"))
return $c
