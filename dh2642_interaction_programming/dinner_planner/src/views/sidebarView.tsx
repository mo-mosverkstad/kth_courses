import type * as React from "react";
import "/src/style.css";
import { dishType, menuPrice, sortDishes } from "../utilities";
import { Dish } from "../dishInterface";

interface SidebarViewProps{
    number: number,
    dishes: Dish[],
    onNumberChange: (num: number) => void,
    onDishInterest: (dish: Dish) => void,
    onDishRemove: (dish: Dish) => void,
}

export function SidebarView(props: SidebarViewProps): React.JSX.Element{
    return <div>
        <span>Number of guests: </span>
        <button onClick={minusButtonACB} disabled={props.number <= 1}>-</button>
        {props.number}
        <button onClick={plusButtonACB}>+</button>
        <table>
            <tbody>
                {sortDishes(props.dishes).map(dishRowCB)}
                <tr>
                    <td className="removeButtonCell"></td>
                    <td className="dishNameCell">Total:</td>
                    <td className="dishTypeCell"></td>
                    <td className="dishPriceCell quantity">{(props.number * menuPrice(props.dishes)).toFixed(2)}</td>
                </tr>
            </tbody>
        </table>
    </div>;

    function plusButtonACB(): void{
        const newNumber = props.number + 1;
        console.log("number =", newNumber);
        props.onNumberChange(newNumber)
    }

    function minusButtonACB(): void{
        const newNumber = props.number - 1;
        console.log("number =", newNumber);
        props.onNumberChange(newNumber);
    }

    function dishRowCB(dish: Dish): React.JSX.Element{
        return <tr key={dish.id} data-key={dish.id}>
            <td className="removeButtonCell"><button onClick={removeButtonACB}>x</button></td>
            <td className="dishNameCell"><a onClick={clickDishACB} href="#/details">{dish.title}</a></td>
            <td className="dishTypeCell">{dishType(dish)}</td>
            <td className="dishPriceCell quantity">{(props.number * dish.pricePerServing).toFixed(2)}</td>
        </tr>;

        function clickDishACB(): void{
            console.log("click on dish", dish);
            props.onDishInterest(dish);
        }

        function removeButtonACB(): void{
            console.log("remove the dish", dish);
            props.onDishRemove(dish);
        }
    }
}
