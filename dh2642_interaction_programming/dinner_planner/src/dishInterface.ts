export interface Ingredient{
    id: number,
    name: string,
    unit: string,
    aisle: string,
    amount: number,
}

export interface Dish{
    id: number,
    title: string,
    dishTypes?: string[],
    pricePerServing: number,
    summary: string,
    extendedIngredients: Ingredient[],
    image?: string,
    sourceUrl?: string,
    instructions?: string,
}