jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

http:get-binary("http://$HTTP_TEST_SERVER/cgi-bin/test-text?querystring").body.content

