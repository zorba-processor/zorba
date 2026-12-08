(: An element other than opt:options is a type error. :)
import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";

x:canonicalize("<a/>", <enable xmlns="http://zorba.io/modules/xqdoc-options"/>)
