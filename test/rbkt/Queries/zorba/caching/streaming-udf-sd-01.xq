declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
import module namespace debug = "https://zorba-processor.github.io/zorba/modules/util-tests";
import module namespace http = "https://zorba-processor.github.io/zorba/modules/http-client";

declare %an:strictlydeterministic function local:test-04-cache($x, $y)
{
  debug:non-seeakable-streamable-string(),
  http:send-deterministic-request({ "href": "http://$HTTP_TEST_SERVER/cgi-bin/test-text"})("body"),
  serialize($x), 
  serialize($y)  
};

local:test-04-cache(debug:non-seeakable-streamable-string(), {debug:non-seeakable-streamable-string() : debug:non-seeakable-streamable-string()}),
local:test-04-cache(debug:non-seeakable-streamable-string(), {debug:non-seeakable-streamable-string() : debug:non-seeakable-streamable-string()}),
local:test-04-cache(http:send-deterministic-request({ "href": "http://$HTTP_TEST_SERVER/cgi-bin/test-text"})("body"), 1)
