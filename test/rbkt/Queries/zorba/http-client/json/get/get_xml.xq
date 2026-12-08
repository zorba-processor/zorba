jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

parse-xml(http:get("http://$HTTP_TEST_SERVER/cgi-bin/test-xml").body.content)