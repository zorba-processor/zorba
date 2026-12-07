import module namespace m = 'xqueryzorba.org/test/xqddf/ic' at '../xqddf/ic.xqlib';

import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";

import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";

import module namespace dddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";

import module namespace ic_ddl = "https://zorba-processor.github.io/zorba/modules/store/static/integrity-constraints/ddl";


ddl:create($m:empc);

ic_ddl:activate(xs:QName("m:ic_simple"));

try
{
(
dddl:create(xs:QName("m:aaa"))
,
dml:insert($m:empc,
<emp>
<salary>600</salary>
</emp>
)
);
}
catch * 
{
}

dddl:available-collections()

