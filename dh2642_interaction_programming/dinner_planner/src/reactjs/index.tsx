import {createElement, Fragment} from "react";
Object.assign(window, {React: {createElement:createElement, Fragment:Fragment}}); // needed in the lab because it works with both React and Vue

import { createRoot } from "react-dom/client";
import { ReactRoot } from "./ReactRoot"
import { reactiveModel } from "../mobxReactiveModel"

// mount the app in the browser page. Test at http://localhost:8080/react.html
createRoot(document.getElementById('root') as HTMLElement).render(<ReactRoot model={reactiveModel} />);
