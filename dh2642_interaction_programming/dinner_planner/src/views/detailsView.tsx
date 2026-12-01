import type * as React from "react";
import { Dish, Ingredient } from "../dishInterface";

interface DetailsViewProps{
    dishData: Dish,
    guests: number,
    isDishInMenu: boolean,
    addToMenu: () => void,
}
function parseHtml(html: string | undefined): React.ReactNode {
    return <div dangerouslySetInnerHTML={{ __html: html || "" }} />;
}

export function DetailsView(props: DetailsViewProps): React.JSX.Element {
    const dish = props.dishData;
    return (
        <>
            <div className="pageHeader">
                <div className="breadcrumb">You are here: Search &gt; <b>Dish details</b></div>
                <h2>Dish details</h2>
            </div>
            <div>
                <button disabled={props.isDishInMenu} onClick={function addToMenuOnClickACB(): void{
                    props.addToMenu();
                    // user test: stay on the dish page after adding (no jump back to search).
                    // The button becomes disabled because the dish is now in the menu.

                    // window.location.hash="#/search";
                }}>Add to menu</button>
                <button onClick={function cancelOnClickACB(): void{
                    window.location.hash="#/search";
                }}>Go back</button>
            </div>
            <div>
                <h1>{dish.title}</h1>
                <img src={dish.image} />
                <div>Price per serving: {dish.pricePerServing}</div>
                <div>Price for {props.guests} guest(s): {(props.guests * dish.pricePerServing).toFixed(2)}</div>
                <a href={dish.sourceUrl}>Source</a>
                <h2>Instructions:</h2>
                {parseHtml(dish.instructions)}
                <h2>Ingredients:</h2>
                <ul>
                    {dish.extendedIngredients.map(function ingredientCB(ingredient: Ingredient): React.JSX.Element{
                        return <li key={ingredient.id} data-key={ingredient.id}>{ingredient.name} {ingredient.amount} {ingredient.unit}</li>;
                    })}
                </ul>
            </div>
        </>
    );
}
