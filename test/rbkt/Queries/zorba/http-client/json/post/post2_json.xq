jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

variable $result := http:post("http://$HTTP_TEST_SERVER/cgi-bin/test-text", serialize({"hello":"world"}));

$result.body.content