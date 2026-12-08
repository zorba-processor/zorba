(: An element other than opt:options, in a former Zorba namespace too, is a
   type error. :)
import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";

x:parse("<a/>", <options xmlns="http://zorba.io/modules/other"/>)
