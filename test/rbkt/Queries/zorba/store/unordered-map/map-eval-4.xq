import module namespace map = "https://zorba-processor.github.io/zorba/modules/unordered-maps";
import module namespace reflection = "https://zorba-processor.github.io/zorba/modules/reflection";

map:create("map", xs:QName("xs:string"),{ "persistent": false() });
reflection:eval('map:available-maps()')

