import { Summary } from "./summaryPresenter.js";
import { Sidebar } from "./sidebarPresenter.js";
import { Search } from "./searchPresenter.js";
import { Details } from "./detailsPresenter.js";
import { SuspenseView } from "../views/suspenseView";
import { h } from "vue";
import { createRouter, createWebHashHistory, RouterView } from "vue-router";
import type { ComponentType } from "react";
import type { DinnerModel } from "../dinnerModelInterface";
import { PresenterProps } from "../presenterProps.js";
import { Presenter } from "../presenterProps";
import { VueFragment } from "./vueFragment";
import { GoogleAuth } from "./googleAuthPresenter";

function routePresenter(presenter: Presenter, model: DinnerModel){
    return {
        render: function renderPresenter(){
            return h(presenter, {model});
        },
    };
}

function makeRouter(model: DinnerModel){
    return createRouter({
        history: createWebHashHistory(),
        routes: [
            { path: "/", component: routePresenter(Search, model) },
            { path: "/search", component: routePresenter(Search, model) },
            { path: "/summary", component: routePresenter(Summary, model) },
            { path: "/details", component: routePresenter(Details, model) },
        ],
    });
}

function VueRoot(props: PresenterProps){
    if (props.model.user === undefined){
        return <SuspenseView promise="model-loading" />;
    }
    if (!props.model.user){
        return <GoogleAuth model={props.model} />;
    }
    if (!props.model.ready){
        return <VueFragment>
            <GoogleAuth model={props.model} />
            <SuspenseView promise="model-loading" />
        </VueFragment>;
    }

    const RouterViewForJSX = RouterView as unknown as ComponentType;

    return (<VueFragment>
                <GoogleAuth model={props.model} />
                <div className="flexParent">
                    <div className="sidebar"><Sidebar model={props.model} /></div>
                    <div className="mainContent"><RouterViewForJSX /></div>
                </div>
            </VueFragment>
           );
}

export { makeRouter, VueRoot }

