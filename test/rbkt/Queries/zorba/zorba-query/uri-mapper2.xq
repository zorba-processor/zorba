import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

declare namespace resolver = 'https://zorba-processor.github.io/zorba/modules/zorba-query/url-resolver';
declare namespace mapper = 'https://zorba-processor.github.io/zorba/modules/zorba-query/uri-mapper';
declare namespace op = "https://zorba-processor.github.io/zorba/options/features";
declare namespace f = "https://zorba-processor.github.io/zorba/features";

declare function mapper:uri-mapper($namespace as xs:string, $entity as xs:string)
{
  if ($namespace = 'http://test' and $entity = 'schema')
  then resolve-uri('test.xsd')
  else ()
};

variable $queryID := zq:prepare-main-module
(
  "import schema namespace test = 'http://test'; validate{<test:test><test:subtest>a</test:subtest><test:subtest2>a</test:subtest2></test:test>}", 
  (),
  mapper:uri-mapper#2
);
zq:evaluate($queryID)
