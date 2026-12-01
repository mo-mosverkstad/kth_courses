import { useMemo } from "react";
import { createHashRouter, RouterProvider } from "react-router-dom";
import { observer } from "mobx-react-lite";
import { PresenterProps } from "../presenterProps";
import { Summary } from "./summaryPresenter";
import { Sidebar } from "./sidebarPresenter";
import { Details } from "./detailsPresenter";
import { Search } from "./searchPresenter";
import { SuspenseView } from "../views/suspenseView";
import type { DinnerModel } from "../dinnerModelInterface";
import { GoogleAuth } from "./googleAuthPresenter";
import { EmailPasswordAuth } from "./emailPasswordAuthPresenter";

function makeRouter(model: DinnerModel){
    return createHashRouter([{
        path: "/",
        element: <Search model={model} />,
    }, {
        path: "/search",
        element: <Search model={model} />,
    }, {
        path: "/summary",
        element: <Summary model={model} />,
    }, {
        path: "/details",
        element: <Details model={model} />,
    }]);
}

const ReactRoot = observer(function ReactRootRender(props: PresenterProps){
    const model = props.model;
    const router= useMemo(function createRouterForModel(){
        return makeRouter(model);
    }, [model]);

    if (model.user && !model.ready){
        return <SuspenseView promise="model-loading" />;
    }

    if (model.user && model.ready)
        return <>
            <GoogleAuth model={model} />
            {model.user === null ? <EmailPasswordAuth model={model} /> : null}
            <div className="flexParent">
                <div className="sidebar"><Sidebar model={props.model} /></div>
                <div className="mainContent"><RouterProvider router={router} /></div>
            </div>
        </>;
    
    return <>
        <GoogleAuth model={model} />
        {model.user === null ? <EmailPasswordAuth model={model} /> : null}
    </>;
});

export { ReactRoot };
