import type * as React from "react";
import {sortIngredients} from "../utilities.js";
import { Ingredient } from "../dishInterface";
import "/src/style.css"

interface SummaryViewProps{
    people: number,
    ingredients: Ingredient[],
}

/* Functional JSX component. Name must start with capital letter */
export function SummaryView(props: SummaryViewProps): React.JSX.Element{
    return (
            <div className="debug">
              <div className="pageHeader">
                <div className="breadcrumb">You are here: Search &gt; <b>Summary</b></div>
                <h2>Shopping list summary</h2>
              </div>
              <button onClick={function backToSearchACB(): void{
                  window.location.hash="#/search";
              }}>Back to Search</button>
  


              {/* TW 1.2 note the syntax: {JS_expression_or_comment} */}
              Summary for <span title="nr guests">{props.people}</span> {props.people === 1 ? "person" : "persons"}:




              <table>
                <thead>
                  <tr>
                    <th>Name</th>
                    <th>Aisle</th>
                    <th>Quantity</th>
                    <th>unit</th>
                  </tr>
                </thead>
                <tbody>
                  { //  <---- in JSX/HTML, with this curly brace, we go back to JavaScript
                    // Here Array Rendering is used to generate a table row for each element of the ingredients prop (an array) 
                    // props.ingredients.map(ingredientTableRowCB);
                    sortIngredients(props.ingredients).map(ingredientTableRowCB)
                  }
                </tbody>
              </table>

              




            </div>
    );
    
    /* callback for Array Rendering in TW 1.3 */
    function ingredientTableRowCB(ingr: Ingredient): React.JSX.Element{
        return <tr key={ingr.id} data-key={ingr.id}>
                 <td>{ingr.name}</td>
                 <td>{ingr.aisle}</td>
                 <td className="quantity">{(props.people * ingr.amount).toFixed(2)}</td>
                 <td>{ingr.unit}</td>
               </tr>;
    }
}

