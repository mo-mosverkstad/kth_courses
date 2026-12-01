import { createApp, h, Fragment } from "vue";
import { makeRouter, VueRoot } from "./VueRoot";
import { reactiveModel } from "../vueReactiveModel";
Object.assign(window, {React: {createElement:h, Fragment:Fragment}}); // needed in the lab because it works with both React and Vue

// mount the app in the browser page. Test at http://localhost:8080/vue.html
const app= createApp(function renderRoot(){
    return VueRoot({model: reactiveModel});
});
app.use(makeRouter(reactiveModel));
app.mount('#root'); 


