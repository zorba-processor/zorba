import module namespace m = 'xqueryzorba.org/test/xqddf/ic' at 'ic.xqlib';
import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";
import module namespace ic_ddl = "https://zorba-processor.github.io/zorba/modules/store/static/integrity-constraints/ddl";

ddl:create($m:empc);
ic_ddl:activate(xs:QName("m:ic_simple"));

(
ic_ddl:deactivate(xs:QName("m:ic_simple")),
ic_ddl:deactivate(xs:QName("m:ic_simple")) 
);

"OK"
