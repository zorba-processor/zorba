(: Errors are raised in the current errors namespace; a catch clause that
   names the former one does not match them. :)
import module namespace map = "http://zorba.io/modules/unordered-maps";

declare namespace err = "http://www.w3.org/2005/xqt-errors";
declare namespace old = "http://zorba.io/errors";

try {
  map:get("no-such-map", 1)
} catch old:* {
  "former namespace"
} catch * {
  namespace-uri-from-QName($err:code)
}
