import "./teacherFetch"; // protection against fetch() in infinite loops
import { observable, configure, autorun, reaction } from "mobx";
import { model } from "./DinnerModel"
import { Dish } from "./dishInterface"
import { connectToPersistence } from "./firestoreModel"

configure({ enforceActions: "never", });  // we don't use Mobx actions in the Lab

export const reactiveModel=observable(model);

autorun(
    function currentDishEffectACB(): void{ reactiveModel.currentDishEffect(); }
);

connectToPersistence(reactiveModel, reaction);


// Demo menu entries, kept for reference:
// reactiveModel.addToMenu(dishesConst[0])
// reactiveModel.addToMenu(dishesConst[1])
// reactiveModel.addToMenu(dishesConst[3])
// reactiveModel.addToMenu(dishesConst[7])

reactiveModel.doSearch({});
// reactiveModel.doSearch({ type:"dessert", query:"tiramisu" });


// ------ for Lab debug purposes ----------
// making the reactive model available at the browser JavasScript Console
// making some example dishes available 
import {dishesConst} from "./dishesConst";

declare global {
    interface Window {
        dishesConst: Dish[];
    }
}

window.dishesConst = dishesConst;

// reactiveModel.addToMenu(dishesConst[2]); //You can test with more/different dishes
