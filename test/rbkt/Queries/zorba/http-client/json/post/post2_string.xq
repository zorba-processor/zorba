jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

variable $result := http:post("http://$HTTP_TEST_SERVER/cgi-bin/test-text", "poststring");

$result.body.content