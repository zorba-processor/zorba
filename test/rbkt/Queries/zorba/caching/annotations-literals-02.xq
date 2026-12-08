declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

declare %an:strictlydeterministic %an:exclude-from-cache-key(1,"a") function local:foo($x as xs:integer)
{
  1
};

local:foo(1)