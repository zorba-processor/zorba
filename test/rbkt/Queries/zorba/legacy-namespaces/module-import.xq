(: A module imported under its former namespace (http://zorba.io/ or
   http://www.zorba.io/) is the module under the current one, and the prefix
   is bound to the current namespace. :)
import module namespace math = "http://zorba.io/modules/math";
import module namespace str = "http://www.zorba.io/modules/string";

math:cosh(0), str:materialize("a"), namespace-uri-from-QName(xs:QName("math:cosh"))
