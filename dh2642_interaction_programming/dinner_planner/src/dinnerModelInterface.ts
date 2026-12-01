import type { Dish } from "./dishInterface";
import type { PromiseState } from "./resolvePromise";
import type { SearchParams } from "./searchParamsInterface";
import { User } from "firebase/auth";

export interface DinnerModel {
    user?: User | null,
    numberOfGuests: number,
    dishes: Dish[],
    currentDishId: number | null,
    searchParams: SearchParams,
    searchResultsPromiseState: PromiseState<Dish[]>,
    currentDishPromiseState: PromiseState<Dish>,
    ready?: boolean,
    setCurrentDishId(dishId: number): void,
    setNumberOfGuests(numberOfGuests: number): void,
    addToMenu(dishToAdd: Dish): void,
    addDishToMenuById(dishId: number): void,
    removeFromMenu(dishToRemove: Dish): void,
    setSearchQuery(query: string): void,
    setSearchType(type: string): void,
    doSearch(params: SearchParams): void,
    currentDishEffect(): void,
}
