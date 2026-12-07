import module namespace ddl =
    "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/w3c/ddl";

declare variable $coll := "https://zorba-processor.github.io/zorba/collection";

ddl:create($coll);

fn:count(fn:collection($coll))
