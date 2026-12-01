import { observer } from "mobx-react-lite";
import { DetailsView } from "../views/detailsView";
import { SuspenseView } from "../views/suspenseView";
import { PresenterProps } from "../presenterProps";
import { Dish } from "../dishInterface";

const Details = observer(function DetailsRender(props: PresenterProps){
    let model = props.model;
    let promiseState = model.currentDishPromiseState;
    function addToMenuACB(){
        const menuItem = model.currentDishPromiseState.data;
        if (menuItem)
            model.addToMenu(menuItem);
    }
    if (promiseState.data){
        const isDishInMenuACB = function checkDishInMenuCB(dish: Dish){
            return dish.id == model.currentDishId;
        };
        return <DetailsView dishData={promiseState.data}
                            guests={model.numberOfGuests}
                            isDishInMenu={!!model.dishes.find(isDishInMenuACB )}
                            addToMenu={addToMenuACB} />;
    }
    return <SuspenseView promise={promiseState.promise} error={promiseState.error} />;
})

export {Details};
