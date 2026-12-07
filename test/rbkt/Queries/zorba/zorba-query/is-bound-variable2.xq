import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';
variable $query-key := zq:prepare-main-module('
  declare variable $a external;
  declare variable $b external := 2;
  declare variable $c external;
  $a');
zq:is-bound-variable($query-key, xs:QName('x'))