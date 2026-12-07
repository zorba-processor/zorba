import module namespace reflection = "https://zorba-processor.github.io/zorba/modules/reflection";
import module namespace client = "http://pilman.ch/ns/blubb" at "client.xqlib";

reflection:eval-s("client:tweets1()")
