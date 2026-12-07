jsoniq version "1.0";
import module namespace http = "https://zorba-processor.github.io/zorba/modules/http-client";

variable $req := 
{
  "method" : "GET",
  "href" : "http://$HTTP_TEST_SERVER/cgi-bin/test-xml?querystring"
};

parse-xml(http:send-request($req).body.content)