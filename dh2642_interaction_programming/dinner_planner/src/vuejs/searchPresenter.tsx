import { VueFragment } from "./vueFragment";
import { SearchFormView } from "../views/searchFormView";
import { SearchResultsView } from "../views/searchResultsView";
import { SuspenseView } from "../views/suspenseView";
import { PresenterProps } from "../presenterProps";
import { Dish } from "../dishInterface";

export function Search(props: PresenterProps): React.JSX.Element{
    const model = props.model;
    const promiseState = model.searchResultsPromiseState;
    function searchTextChangeACB(text: string){ model.setSearchQuery(text); }
    function searchTypeChangeACB(type: string){ model.setSearchType(type); }
    function searchNowACB(){ model.doSearch(model.searchParams); }
    function searchResultAddedACB(dish: Dish){ model.addDishToMenuById(dish.id); }
    function searchResultChosenACB(dish: Dish){ model.setCurrentDishId(dish.id); }

    return (
        <VueFragment>
            <SearchFormView dishTypeOptions={["starter", "main course", "dessert"]}
                            text={model.searchParams.query}
                            type={model.searchParams.type}
                            change={searchTextChangeACB}
                            select={searchTypeChangeACB}
                            submit={searchNowACB}/>
            {promiseState.promise && promiseState.data
                ? <SearchResultsView searchResults={promiseState.data}
                                     onDishAdd={searchResultAddedACB}
                                     onDishDetails={searchResultChosenACB} />
                : <SuspenseView promise = {promiseState.promise} error = {promiseState.error} />}
        </VueFragment>
    );
}
