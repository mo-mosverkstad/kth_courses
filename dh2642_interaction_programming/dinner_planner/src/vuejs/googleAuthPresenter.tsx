import type { JSX } from "react";
import { ref } from "vue";
import { LoginWithView } from "../views/loginWithView";
import { LoggedInUserView } from "../views/loggedInUserView";
import { SuspenseView } from "../views/suspenseView";
import type { PresenterProps } from "../presenterProps";
import { authModel } from "../auth";

const loginError = ref<Error | null>(null);

export function GoogleAuth(props: PresenterProps): JSX.Element {
    const user = props.model.user;

    if (user === undefined)
        return <SuspenseView promise="model-loading" />;
    if (user)
        return <LoggedInUserView email={user.email} onLogout={onLogoutACB} />;

    if (loginError.value)
        return <LoginWithView provider="Google" onLogin={onLoginACB} error={loginError.value} />;
    else
        return <LoginWithView provider="Google" onLogin={onLoginACB} />;

    function onLoginACB(): void {
        loginError.value = null;
        authModel.signInGoogleWithPopup().then(function loginSuccessACB(): void {
            loginError.value = null;
        }).catch(function loginErrorACB(error: Error): void {
            loginError.value = error;
        });
    }

    function onLogoutACB(): void {
        authModel.signOutGoogle();
    }
}
