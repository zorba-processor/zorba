import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

declare namespace resolver = 'https://zorba-processor.github.io/zorba/modules/zorba-query/url-resolver';
declare namespace mapper = 'https://zorba-processor.github.io/zorba/modules/zorba-query/uri-mapper';
declare namespace op = "https://zorba-processor.github.io/zorba/options/features";
declare namespace f = "https://zorba-processor.github.io/zorba/features";

declare function resolver:url-resolver($namespace as xs:string, $entity as xs:string) {
  if($namespace = 'http://foo')
  then "module namespace test = 'http://test'; declare function test:foo(){'foo'};"
  else ()
};

declare function mapper:uri-mapper($namespace as xs:string, $entity as xs:string)
{
   if($namespace = 'http://test')
   then 'http://foo'
   else ()
};

variable $queryID := zq:prepare-main-module
(
  "import module namespace test = 'http://test'; test:foo()", 
  resolver:url-resolver#2, mapper:uri-mapper#2
);
variable $query-plan := zq:query-plan($queryID); 
variable $queryID2 := zq:load-from-query-plan($query-plan, resolver:url-resolver#2, mapper:uri-mapper#2);
zq:evaluate ($queryID2)
