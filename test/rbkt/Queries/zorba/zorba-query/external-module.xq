import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

variable $query-key := zq:prepare-main-module('
    import module namespace r = "https://zorba-processor.github.io/zorba/modules/random";

    count((for $i in 1 to 10 return r:random(10), r:random())) eq 101
    ');
zq:evaluate($query-key)