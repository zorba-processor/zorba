(: In a query loaded with zq:load-from-query-plan#3, fetch:content in a loop calls the resolver function item once per iteration. :)
import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';
import module namespace r = 'https://zorba-processor.github.io/zorba/modules/random';
declare namespace an = 'https://zorba-processor.github.io/zorba/annotations';
declare namespace resolver = 'https://zorba-processor.github.io/zorba/modules/zorba-query/url-resolver';

declare %an:nondeterministic function resolver:url-resolver($uri as xs:string, $entity as xs:string) {
  if ($uri = 'http://zorba-tests.example.org/resolver-fetch')
  then r:uuid()
  else ()
};

variable $queryID := zq:prepare-main-module(
  "import module namespace fetch = 'https://zorba-processor.github.io/zorba/modules/fetch';
   count(distinct-values(
     for $i in 1 to 3
     return fetch:content-binary('http://zorba-tests.example.org/resolver-fetch')))",
  resolver:url-resolver#2, ());
variable $plan := zq:query-plan($queryID);
variable $queryID2 := zq:load-from-query-plan($plan, resolver:url-resolver#2, ());
zq:evaluate($queryID2)
