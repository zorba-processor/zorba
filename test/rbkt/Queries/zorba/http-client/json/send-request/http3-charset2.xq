jsoniq version "1.0";
import module namespace http = "https://zorba-processor.github.io/zorba/modules/http-client";
declare namespace err= "http://www.w3.org/2005/xqt-errors";

variable $req2:= 
{
  "method": "POST",
  "href": "http://$HTTP_TEST_SERVER/http-test-data/request.php",
  "headers": {"foo":"bar"},
  "body": {
    "media-type": "multipart/form-data; boundary=----------------------------4ebf00fbcf09",
    "content": "
      Dies ist ein kleiner Test
    "
}};

parse-xml(http:send-request($req2)("body")("content"))