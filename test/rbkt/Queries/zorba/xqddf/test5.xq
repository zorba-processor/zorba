import module namespace guestbook = "http://test.example.com/guestbook" at "test5.xqlib";


import module namespace db = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";


db:create($guestbook:entries);
