import { observer } from "mobx-react-lite";
import { SidebarView } from "../views/sidebarView";
import { PresenterProps } from "../presenterProps";
import { Dish } from "../dishInterface";

const Sidebar = observer(             // needed for the presenter to update (its view) when relevant parts of the model change
    function SidebarRender(props: PresenterProps){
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
);

export { Sidebar };
