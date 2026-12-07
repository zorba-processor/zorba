import module namespace d="www.data.com" at "match_veq_06.xqlib";

import module namespace doc = 
  "https://zorba-processor.github.io/zorba/modules/store/documents";

import module namespace ddl = 
  "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";

import module namespace dml = 
  "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";

import module namespace iddl = 
  "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";


ddl:create($d:parents);

iddl:create($d:idx);

d:add-document(xs:anyURI("http://www.xmlteam.com/zorba/repo/index"), true());


dml:collection($d:parents)
,
"
"
