import type * as React from "react";
import { Dish } from "../dishInterface";

interface SearchResultsViewProps{
    searchResults: Dish[],
    onDishAdd: (dish: Dish) => void,
    onDishDetails: (dish: Dish) => void,
}

export function SearchResultsView(props: SearchResultsViewProps): React.JSX.Element{
    return <div>
        {props.searchResults.map(function searchResultCB(dish: Dish): React.JSX.Element{
            return <span key={dish.id} data-key={dish.id} className="searchResult" style={{display: "inline-block", textAlign: "center", verticalAlign: "top"}} onClick={function dishOnClickACB(): void{
                // user test: opening the details page on every card click was found annoying,
                // so the card itself puts the dish straight on the menu
                props.onDishAdd(dish);
            }}>
                <button type="button" className="searchResultInfo" title="Show dish details" aria-label={"Show details for " + dish.title} onClick={function infoOnClickACB(event: React.MouseEvent<HTMLButtonElement>): void{
                    // the button is inside the card, so the card's own click must not fire too
                    event.stopPropagation();
                    props.onDishDetails(dish);
                    window.location.hash="#/details";
                }}>i</button>
                <img src={dish.image} height="100" />
                <div>{dish.title}</div>
            </span>;
        })}
    </div>;
}
