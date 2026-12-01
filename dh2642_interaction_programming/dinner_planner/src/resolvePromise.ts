export interface PromiseError {
    message: string;
}

export interface PromiseState<T>{
    promise?: Promise<T> | null,
    data?: T | null,
    error?: PromiseError | null
};

export function resolvePromise<T>(prms: Promise<T> | null | undefined, promiseState: PromiseState<T>){
    promiseState.promise = prms;
    promiseState.data = null;
    promiseState.error = null;
    prms?.then(dataACB)?.catch(errorACB);
    function dataACB(data: T){
        if (promiseState.promise == prms){
            promiseState.data = data;
        }
    }
    function errorACB(errorMessage: PromiseError){
        if (promiseState.promise == prms){
            promiseState.error = errorMessage;
        }
    }
}