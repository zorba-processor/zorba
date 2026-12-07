import module namespace refl = "https://zorba-processor.github.io/zorba/modules/reflection";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:create() 
{
  let $seq := for $i in 1 to 50 return <a>{$i}</a>
  return 
    insert nodes $seq into <b/>;
};


refl:eval-s("local:create()")
