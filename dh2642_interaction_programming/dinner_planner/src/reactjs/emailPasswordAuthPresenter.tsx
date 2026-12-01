
import * as React from "react";
import { useState } from "react";
import { EmailPasswordAuthView } from "../views/emailPasswordAuthView.js";
import { LoggedInUserView } from "../views/loggedInUserView.js";
import { SuspenseView } from "../views/suspenseView";
import type { PresenterProps } from "../presenterProps.js";
import { authModel } from "../auth.js";

export function EmailPasswordAuth(props: PresenterProps): React.JSX.Element {
    const [loginError, setLoginError] = useState<Error | null>(null);
    const user = props.model.user;

    if (user === undefined)
        return <SuspenseView promise="model-loading" />;

    if (user)
        return <LoggedInUserView email={user.email} onLogout={onLogoutACB} />;

    if (loginError)
        return <EmailPasswordAuthView onSignIn = {onLoginACB} onSignUp={onSignUpACB} error={loginError} />;
    else
        return <EmailPasswordAuthView onSignIn = {onLoginACB} onSignUp={onSignUpACB} />;

    function onLoginACB(username: string, password: string): void {
        setLoginError(null);

        authModel.signInWithEmailAndPassword(username, password)
            .catch(function loginErrorACB(error: Error): void {
                setLoginError(error);
            });
    }

    function onSignUpACB(username: string, password: string): void {
        setLoginError(null);

        authModel.createUserWithEmailAndPassword(username, password)
            .catch(function signUpErrorACB(error: Error): void {
                setLoginError(error);
            });
    }

    function onLogoutACB(): void {
        authModel.signOutGoogle();
    }
}
