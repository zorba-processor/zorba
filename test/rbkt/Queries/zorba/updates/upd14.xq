import schema namespace f = "http://www.evaluescience.com/schemas/forms" at "forms.xsd";

declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

declare %an:sequential function local:test2() 
{
   variable $form := validate strict {
     <f:form>
       <f:hidden name="myid" value="3"/>
     </f:form>
   };

   replace value of node $form/f:hidden/@value with "hello";

   "ok"
};


local:test2()
