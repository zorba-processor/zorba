import module namespace zq = 'https://zorba-processor.github.io/zorba/modules/zorba-query';

variable $query-key := zq:prepare-main-module('
import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/dynamic/collections/ddl";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare %an:sequential function local:foo() {
  ddl:create(xs:QName("hola"),(<a/>,<b/>));                  
  
  exit returning true();
};

local:foo()
');    
variable $xml := doc("context-item.xml");
zq:bind-context-item($query-key, $xml);  
zq:evaluate-sequential($query-key)
 
