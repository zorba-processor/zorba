import module namespace m = 'xqueryzorba.org/test/xqddf/ic' at '../xqddf/ic.xqlib';

import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";

import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";

import module namespace ic_ddl = "https://zorba-processor.github.io/zorba/modules/store/static/integrity-constraints/ddl";

ddl:create($m:empc);

variable $test:=<root><child><childchild/></child></root>;

ic_ddl:activate(xs:QName("m:ic_simple"));


try
{
(
  replace value of node $test/child with "x",

  delete node $test/child/childchild,

  dml:insert($m:empc, <emp><salary>600</salary></emp>)
);
}
catch * 
{
}

$test
