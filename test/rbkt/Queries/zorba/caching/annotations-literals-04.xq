declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

declare %an:strictlydeterministic %an:exclude-from-cache-key(1) function local:foo()
{
  1
};

local:foo()