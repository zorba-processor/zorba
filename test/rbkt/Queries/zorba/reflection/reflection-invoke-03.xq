import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reflection";

ref:invoke(xs:QName("fn:sum"), ((1 to 100)[.<5], 2))
