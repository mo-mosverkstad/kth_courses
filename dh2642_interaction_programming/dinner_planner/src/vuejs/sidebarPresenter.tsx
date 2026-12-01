import { SidebarView } from "../views/sidebarView";
import { PresenterProps } from "../presenterProps";
import { Dish } from "../dishInterface";

export function Sidebar(props: PresenterProps){
    function onNumberChangeACB(num: number){
        props.model.setNumberOfGuests(num);
    }

    function onDishInterestACB(dish: Dish){
        props.model.setCurrentDishId(dish.id);
    }

    function onDishRemoveACB(dish: Dish){
        props.model.removeFromMenu(dish);
    }

    return <SidebarView number={props.model.numberOfGuests}
                        dishes={props.model.dishes}
                        onNumberChange={onNumberChangeACB}
                        onDishInterest={onDishInterestACB}
                        onDishRemove={onDishRemoveACB}/>;
}
