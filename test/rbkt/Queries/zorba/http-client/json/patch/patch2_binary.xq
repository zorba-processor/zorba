jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

(: value is "hello there" in base64 :)
variable $arg as xs:base64Binary := "aGVsbG8gdGhlcmUK" cast as xs:base64Binary;
variable $arg-hex as xs:hexBinary := xs:hexBinary($arg);
variable $result :=
  http:patch("http://$HTTP_TEST_SERVER/cgi-bin/test-text", $arg-hex);

$result.body.content

