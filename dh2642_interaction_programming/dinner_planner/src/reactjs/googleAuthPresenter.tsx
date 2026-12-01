import * as React from "react";
import { useState } from "react";
import { LoginWithView } from "../views/loginWithView";
import { LoggedInUserView } from "../views/loggedInUserView";
import { SuspenseView } from "../views/suspenseView";
import type { PresenterProps } from "../presenterProps";
import { authModel } from "../auth.js";

export function GoogleAuth(props: PresenterProps): React.JSX.Element {
    const [loginError, setLoginError] = useState<Error | null>(null);
    const user = props.model.user;

    if (user === undefined)
        return <SuspenseView promise="model-loading" />;
    if (user)
        return <LoggedInUserView email={user.email} onLogout={onLogoutACB} />;

    if (loginError)
        return <LoginWithView provider="Google" onLogin={onLoginACB} error={loginError} />;
    else
        return <LoginWithView provider="Google" onLogin={onLoginACB} />;

    function onLoginACB(): void {
        setLoginError(null);
        authModel.signInGoogleWithPopup().then(function loginSuccessACB(): void {
            setLoginError(null);
        }).catch(function loginErrorACB(error: Error): void {
            setLoginError(error);
        });
    }

    function onLogoutACB(): void {
        authModel.signOutGoogle();
    }
}
