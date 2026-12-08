import module namespace map = "https://zorba-processor.github.io/zorba/modules/unordered-maps";


let $name := "first"
let $type := "integer"
return
  {
    map:create($name, $type);
    map:drop("second");
  }
