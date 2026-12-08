import module namespace f = "http://expath.org/ns/file";
import module namespace s = "https://zorba-processor.github.io/zorba/modules/string";

s:split(f:read-text(fn:resolve-uri("token01.txt")), "bc"),
s:split(s:materialize(f:read-text(fn:resolve-uri("token01.txt"))), "bc")
