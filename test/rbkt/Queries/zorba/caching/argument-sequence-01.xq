import module namespace debug = "https://zorba-processor.github.io/zorba/modules/util-tests";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

declare %an:strictlydeterministic function local:test-02-cache($arg)
{
  serialize($arg),
  debug:uuid()
};

local:test-02-cache((xs:integer(1), <a/>, {"a" : 1}, [1]))[1],
local:test-02-cache((xs:integer(1), <a/>, {"a" : 1}, [1]))[1] 