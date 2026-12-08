import module namespace debug = "https://zorba-processor.github.io/zorba/modules/util-tests";

debug:test-01-cache(2),
"
",
debug:test-01-cache(12),
"
",
debug:test-01-cache(2),
"
",
debug:test-01-cache(12),
"
",
debug:test-01-cache(22),
"
",
debug:test-01-cache(22),
"
"
