jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

declare namespace exp="http://expath.org/ns/http-client";

http:head("http://$HTTP_TEST_SERVER/cgi-bin/test-binary").headers.("Content-Type")