import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

variable $arg := "hello";
variable $result :=
  http:patch("http://localhost:99558/cgi-bin/test-text", $arg,
           "application/octet-stream");

$result[2]

