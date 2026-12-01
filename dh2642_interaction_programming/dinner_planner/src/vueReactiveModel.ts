import "./teacherFetch"; // protection against fetch() in infinite loops
import { reactive, watch, watchEffect } from "vue";

import { model } from "./DinnerModel";
import { connectToPersistence } from "./firestoreModel";

export const reactiveModel=reactive(model);

connectToPersistence(reactiveModel, watch);

watchEffect(
    function currentDishEffectACB(): void{ reactiveModel.currentDishEffect(); }
);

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

window.dishesConst = dishesConst;

// reactiveModel.addToMenu(dishesConst[2]); //You can test with more/different dishes
