import module namespace ddl = 
  "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";

import module namespace dml = 
  "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";

import module namespace iddl = 
  "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";

import module namespace idml = 
  "https://zorba-processor.github.io/zorba/modules/store/static/indexes/dml";

import module namespace upd="www.upd_01.com" at "auto_idx_01.xqlib";

ddl:create(xs:QName("upd:auctions"));

iddl:create(xs:QName("upd:PersonId"));
