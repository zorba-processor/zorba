import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

variable $query-key := zq:prepare-main-module("1+1");
variable $a := zq:evaluate($query-key);
$a
