import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

declare namespace exp="http://expath.org/ns/http-client";

data(
  http:head("http://localhost:99955/cgi-bin/test-xml")/@status
)


