import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

declare namespace resolver = 'https://zorba-processor.github.io/zorba/modules/zorba-query/url-resolver';

declare namespace op = "https://zorba-processor.github.io/zorba/options/features";
declare namespace f = "https://zorba-processor.github.io/zorba/features";

declare function resolver:url-resolver($namespace as xs:string, $entity as xs:string) {
  if($namespace = 'http://test' and $entity = 'schema')
  then 
    doc('test.xsd')
  else 
    ()
};

variable $contextQueryID := zq:prepare-main-module(
  "import schema namespace test = 'http://test';
  declare variable $cwd as xs:anyURI external;
  validate { doc(resolve-uri('test.xml', $cwd)) }",
  resolver:url-resolver#2, ());
zq:bind-variable($contextQueryID, fn:QName("", "cwd"), resolve-uri("."));
variable $contextItem := zq:evaluate($contextQueryID);

variable $queryID := zq:prepare-main-module(
  "import schema namespace test = 'http://test'; //*:test",
  resolver:url-resolver#2, ());
zq:bind-context-item($queryID, $contextItem);
zq:evaluate($queryID)
