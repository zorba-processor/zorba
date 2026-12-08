import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

variable $result :=
  http:delete("http://localhost:99558/cgi-bin/test-text");

$result[2]
