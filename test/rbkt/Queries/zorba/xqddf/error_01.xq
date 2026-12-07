import module namespace error = "http://www.example.com/error" at "error_01.xqlib";

declare namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";


ddl:create($error:collection);
