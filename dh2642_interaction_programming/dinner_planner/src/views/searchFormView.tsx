/* type-only: see detailsView.tsx */
import type * as React from "react";

interface SearchFormViewInterface{
    dishTypeOptions: string[],
    text?: string | null,
    type?: string | null,
    change: (text: string) => void,
    select: (type: string) => void,
    submit: () => void,
}

export function SearchFormView(props: SearchFormViewInterface): React.JSX.Element {
    return (
        <div>
            <div className="pageHeader">
                <div className="breadcrumb">You are here: <b>Search</b></div>
                <h2>Find dishes</h2>
            </div>
            {/* user test: pressing Enter in the text field also starts the search.
                A form "submit" event works the same in React and Vue (onKeyDown does not in Vue). */}
            <form style={{display: "inline"}} onSubmit={function formOnSubmitACB(evt: React.SubmitEvent<HTMLFormElement>): void{
                evt.preventDefault(); // do not reload the page
                props.change(evt.target.querySelector("input")?.value || ""); // Vue's onChange may not have fired yet
                props.submit();
            }}>
            <input onChange={function inputOnChangeACB(evt: React.ChangeEvent<HTMLInputElement, HTMLInputElement>): void{
                props.change(evt.target.value);
            }} type="text" value={props.text || ""} />
            </form>
            <select onChange={function selectOnChangeACB(evt: React.ChangeEvent<HTMLSelectElement, HTMLSelectElement>): void{
                props.select(evt.target.value);
            }} name="" id="" value={props.type || ""}>
                <option value="">Choose:</option>
                {
                    props.dishTypeOptions.map(function renderDishTypeCB(element: string, index: number): React.JSX.Element{
                        return <option key={index} value={element}>{element}</option>
                    })
                }
            </select>
            <button onClick={function buttonOnClickACB(): void{
                props.submit();
            }}>Search!</button>
            <button onClick={function summaryButtonOnClickACB(): void{
                window.location.hash="#/summary";
            }}>Summary</button>
        </div>
    );
}
