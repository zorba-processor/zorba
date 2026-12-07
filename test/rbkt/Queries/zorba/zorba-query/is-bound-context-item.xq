import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

variable $query-key := zq:prepare-main-module("insert node <child/> into /parent");  
zq:is-bound-context-item($query-key)
