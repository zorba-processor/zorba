(: read text file with 240 times aaa...aabbb....bb :)
import module namespace file = "http://expath.org/ns/file";
import module namespace s = "https://zorba-processor.github.io/zorba/modules/string";

s:analyze-string( file:read-text( fn:resolve-uri( "text_test1.txt" ) ), "(a+b+)+" )
