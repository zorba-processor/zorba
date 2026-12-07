import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/dml";

variable $notes := xs:QName("notes");

ddl:create($notes);
dml:insert-last($notes, (<note n="1">buy milk</note>, <note n="2">call mom</note>));
dml:insert-last($notes, <note n="3">fix bug</note>);
dml:delete(dml:collection($notes)[@n = "2"]);

<notes count="{count(dml:collection($notes))}">{ dml:collection($notes) }</notes>
