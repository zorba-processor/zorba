import module namespace map = "https://zorba-processor.github.io/zorba/modules/unordered-maps";
import module namespace reflection = "https://zorba-processor.github.io/zorba/modules/reflection";

map:create("map", xs:QName("xs:string"),{ "persistent": false() });
map:insert("map", "test", 1);
reflection:eval-s('map:create("map", xs:QName("xs:string"))')
