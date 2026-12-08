import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

(: Connect to an invalid server :)
http:get-binary("http://localhost:9998/cgi-bin/test-xml?foo&amp;")[2]

