jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

variable $result := http:patch("http://$HTTP_TEST_SERVER/cgi-bin/test-text", serialize({"hello":"world"}), "application/json");
$result.body.content

