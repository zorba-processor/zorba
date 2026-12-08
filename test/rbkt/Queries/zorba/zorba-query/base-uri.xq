import module namespace zq = "https://zorba-processor.github.io/zorba/modules/zorba-query";

variable $q := zq:prepare-main-module("fn:static-base-uri()");
zq:evaluate($q)