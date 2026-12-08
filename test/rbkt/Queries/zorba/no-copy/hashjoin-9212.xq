declare namespace opt = "https://zorba-processor.github.io/zorba/options/optimizer";

declare option opt:enable "for-serialization-only";

<karteikasten>{
for $book in doc("books.xml")//book
let $anzahl:=count($book/author)
order by $anzahl descending
return
<gruppe anzahl="{$anzahl}">{
  for $book in doc("books.xml")//book
  where count($book/author)=$anzahl
  return $book
}</gruppe>
}</karteikasten>
