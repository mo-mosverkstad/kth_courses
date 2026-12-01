import { PROXY_URL, PROXY_GROUP, PROXY_KEY } from "./apiConfig";
import { Dish } from "./dishInterface";
import { SearchParams } from "./searchParamsInterface";

export function searchDishes(searchParams: SearchParams): Promise<Dish[]>{
    const searchParamsRecord: Record<string, string> = {};

    if (searchParams.query) searchParamsRecord.query = searchParams.query;
    if (searchParams.type) searchParamsRecord.type = searchParams.type;
    const queryParams = new URLSearchParams(searchParamsRecord);
    const url = `${PROXY_URL}/recipes/complexSearch?${queryParams}`;

    return fetch(url, {
        headers: {
            "X-DH2642-Key": PROXY_KEY,
            "X-DH2642-Group": PROXY_GROUP,
        },
    }).then(gotResponseACB).then(gotResultsACB);

    function gotResponseACB(response: Response): Promise<{results: Dish[]}> {
        return response.json();
    }

    function gotResultsACB(data: { results: Dish[] }): Dish[] {
        return data.results;
    }
}

export function getMenuDetails(ids_array: number[]): Promise<Dish[]>{
    const queryParams = new URLSearchParams({ids: ids_array.toString()});
    const url = `${PROXY_URL}/recipes/informationBulk?${queryParams}`;

    return fetch(url, {
        headers: {
            "X-DH2642-Key": PROXY_KEY,
            "X-DH2642-Group": PROXY_GROUP,
        },
    }).then(gotResponseACB);

    function gotResponseACB(response: Response): Promise<Dish[]> {
        if (response.status !== 200) {
            throw new Error(`Recipe details request failed with status ${response.status}`);
        }
        return response.json();
    }
}

export function getDishDetails(id: number): Promise<Dish | undefined>{
    return getMenuDetails([id]).then(arrayToObjectACB);
    function arrayToObjectACB(array: Dish[]): Dish | undefined{
        if (array.length == 0){
            return undefined;
        }
        return array[0];
    }
}
