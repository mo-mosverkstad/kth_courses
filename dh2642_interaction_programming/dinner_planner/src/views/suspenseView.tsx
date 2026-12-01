import { PromiseError, PromiseState } from "../resolvePromise";

interface SuspenseViewProps<T>{
    promise?: Promise<T> | string | null,
    error?: PromiseError | null,
}

export function SuspenseView<T>(props: SuspenseViewProps<T>) {
    if (!props.promise){
        return "no data";
    }
    if (props.error){
        return "Error: " + props.error.message;
    }
    return <img src="https://brfenergi.se/iprog/loading.gif" alt="Loading..." />;
}