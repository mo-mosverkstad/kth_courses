import { observer } from "mobx-react-lite";
import { SummaryView } from "../views/summaryView.jsx";
import { shoppingList } from "../utilities";
import { PresenterProps } from "../presenterProps";

const Summary = observer(             // needed for the presenter to update (its view) when relevant parts of the model change
    function SummaryRender(props: PresenterProps){
        return <SummaryView people={props.model.numberOfGuests}
                            ingredients={shoppingList(props.model.dishes)}/>;
    }
);

export { Summary };
