import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";

put(attribute {"test"}{"test"},"http://www.zorba-xquery.com");
doc:document("http://www.zorba-xquery.com")
