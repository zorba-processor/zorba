jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

for $i in (1 to 2)
return http:post("http://$HTTP_TEST_SERVER/cgi-bin/test-text", "poststring","text/plain");