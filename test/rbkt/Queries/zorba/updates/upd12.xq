import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";

doc:put("foo", document { <foo>bar</foo> });

(
doc:remove("foo"),
doc:remove("foo")
);

"OK"
