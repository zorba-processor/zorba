jsoniq version "1.0";
import module namespace s = "https://zorba-processor.github.io/zorba/modules/string";

s:analyze-string( "abab\nbabba", "(b)a", "m" )
