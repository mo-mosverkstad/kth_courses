import {searchDishes, getMenuDetails, getDishDetails} from "./dishSource";
import { resolvePromise } from "./resolvePromise";
import type { Dish } from "./dishInterface";
import type { SearchParams } from "./searchParamsInterface";
import type { DinnerModel } from "./dinnerModelInterface";

/* 
   The Model keeps the state of the application (Application State). 
   It is an abstract object, i.e. it knows nothing about graphics and interaction.
*/
export const model: DinnerModel = {
    numberOfGuests: 2,
    dishes: [],
    currentDishId: null,  // null means "intentionally empty"
    searchParams: {}, // search parameters
    searchResultsPromiseState: {}, // search parameters, search result promise state
    currentDishPromiseState: {}, // current dish promise state

    setCurrentDishId(dishId: number): void{
        this.currentDishId = dishId;
    },
    
    setNumberOfGuests(numberOfGuests: number): void{
        if (numberOfGuests <= 0 || !Number.isInteger(numberOfGuests))
            throw new Error("number of guests not a positive integer");
        this.numberOfGuests = numberOfGuests;
    },
    
    addToMenu(dishToAdd: Dish): void{
        // array spread syntax exercise
        // It sets this.dishes to a new array [   ] where we spread (...) the elements of the existing this.dishes
        this.dishes= [...this.dishes, dishToAdd];
    },

    /* Puts a dish on the menu when only its id is known, as is the case for a search
       result: complexSearch returns id, title and image, but the sidebar needs the price
       and the summary needs the ingredients, so the full dish is fetched first. */
    addDishToMenuById(dishId: number): void{
        const model = this;
        function sameDishCB(menuDish: Dish): boolean{
            return menuDish.id === dishId;
        }
        getDishDetails(dishId).then(function dishDetailsACB(dish: Dish | undefined): void{
            if (!dish) return;
            // clicking the same card twice should not list the dish twice
            if (model.dishes.some(sameDishCB)) return;
            model.addToMenu(dish);
        }).catch(function dishDetailsErrorACB(error: unknown): void{
            console.error(error);
        });
    },

    // filter callback exercise
    removeFromMenu(dishToRemove: Dish): void{
        function shouldWeKeepDishCB(dish: Dish){
            return dish.id != dishToRemove.id;
        }
        this.dishes = this.dishes.filter(shouldWeKeepDishCB);
    },
    
 
    // more methods will be added here, don't forget to separate them with comma!
    setSearchQuery(query: string): void{
        this.searchParams.query = query;
    },

    setSearchType(type: string): void{
        this.searchParams.type = type;
    },

    doSearch(params: SearchParams): void{
        let promise = null;
        if (params){
            promise = searchDishes(params);
        }
        else{
            promise = searchDishes(this.searchParams);
        }
        resolvePromise(promise, this.searchResultsPromiseState);
    },

    currentDishEffect(): void{
        const dishPromise = this.currentDishId ? getDishDetails(this.currentDishId) : undefined;
        resolvePromise(dishPromise, this.currentDishPromiseState);
    },
};

