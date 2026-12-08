(: Inside a prepared query, each call of fetch:content calls the resolver function item: a resolver that returns a new value per call gives two values for two calls with the same URI. :)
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
   declare variable $u := 'http://zorba-tests.example.org/resolver-fetch';
   count(distinct-values((fetch:content($u), fetch:content($u))))",
  resolver:url-resolver#2, ());
zq:evaluate($queryID)
