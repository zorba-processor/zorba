(: A schema imported under its former namespace binds the prefix to the
   current one, so the options element validates against the bundled schema. :)
import module namespace x = "http://zorba.io/modules/xml";
import schema namespace opt = "http://zorba.io/modules/xml-options";

x:parse("<a>b</a>", validate { <opt:options/> })
