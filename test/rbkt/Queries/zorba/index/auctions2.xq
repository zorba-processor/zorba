import module namespace auctions = "http://www.w3.org/TestModules/auctions" at
                                   "auctions_module1.xqlib";

import module namespace ddl = "https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl";
import module namespace dml = "https://zorba-processor.github.io/zorba/modules/store/static/collections/dml";
import module namespace index_ddl = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl";
import module namespace index_dml = "https://zorba-processor.github.io/zorba/modules/store/static/indexes/dml";

declare namespace err = "http://www.w3.org/2005/xqt-errors";

auctions:create-db();

variable $cities := ();

$cities := for $x in auctions:probe-point-city(xs:QName("auctions:PersonCity"), "Macon")
           return <person id = "{$x/@id}">{$x//city}</person>;

dml:truncate(xs:QName("auctions:auctions"));

$cities := ($cities, 
            for $x in auctions:probe-point-city(xs:QName("auctions:PersonCity"), "Macon")
            return <person id = "{$x/@id}">{$x//city}</person>);

$cities

