import { SummaryView } from "../views/summaryView.jsx";
import { shoppingList } from "../utilities";
import { PresenterProps } from "../presenterProps";

export function Summary(props: PresenterProps){
    return <SummaryView people={props.model.numberOfGuests}
                        ingredients={shoppingList(props.model.dishes)}/>;
}