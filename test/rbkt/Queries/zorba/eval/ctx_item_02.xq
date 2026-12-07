import module namespace refl = "https://zorba-processor.github.io/zorba/modules/reflection";

declare context item := <doc><a/></doc>;

refl:eval("declare context item external; ./a")
