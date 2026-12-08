jsoniq version "1.0";
import module namespace http="https://zorba-processor.github.io/zorba/modules/http-client";

declare namespace h = "http://expath.org/ns/http-client";

variable $http-res-with := 
http:send-request(
{
  "href": "http://$HTTP_TEST_SERVER/remotequeue",
  "method": "HEAD",
  "options": {
    "follow-redirect": true
  }  
});

variable $http-res-without := 
http:send-request(
{
  "href": "http://$HTTP_TEST_SERVER/remotequeue",
  "method": "HEAD",
  "options": {
    "follow-redirect": false
  }  
});

let $status-with := $http-res-with.status
let $status-without := $http-res-without.status
return
  if ($status-without eq 301) then
    $status-with
  else "failed" 
  