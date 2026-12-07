import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

declare namespace op = 'https://zorba-processor.github.io/zorba/options/features';
declare namespace f = 'https://zorba-processor.github.io/zorba/features';

declare function local:url-resolver($namespace as xs:string, $entity as xs:string) {
switch($entity)
case 'schema'
  return switch($namespace)
         case 'http://www.w3.org/XQueryTest' return doc('/tmp/atomic.xsd')
         default return ()
default return ()
};

variable $queryID := zq:prepare-main-module(
  "declare namespace foo='http://test';
   declare namespace foo='http://test';
   1",
   local:url-resolver#2, ());
zq:evaluate($queryID)
