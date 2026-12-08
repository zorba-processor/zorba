import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

zq:prepare-library-module('module namespace foo = "foo:bar"; declare function foo:bar() { 1 }')
