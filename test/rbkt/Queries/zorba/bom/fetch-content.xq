import module namespace file = "http://expath.org/ns/file";
import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";
declare variable $rbktPath as xs:string external;
declare variable $d := concat($rbktPath, "/Queries/zorba/bom/data/");
string-to-codepoints(fetch:content(concat($d, "bom.txt")))[1]
