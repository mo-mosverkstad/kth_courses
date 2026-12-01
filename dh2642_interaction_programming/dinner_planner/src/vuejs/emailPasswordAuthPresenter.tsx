import type { JSX } from "react";
import { ref } from "vue";
import { EmailPasswordAuthView } from "../views/emailPasswordAuthView.js";
import { LoggedInUserView } from "../views/loggedInUserView.js";
import { SuspenseView } from "../views/suspenseView";
import type { PresenterProps } from "../presenterProps.js";
import { authModel } from "../auth.js";

const loginError = ref<Error | null>(null);

export function EmailPasswordAuth(props: PresenterProps): JSX.Element {
    const user = props.model.user;

    if (user === undefined)
        return <SuspenseView promise="model-loading" />;

    if (user)
        return <LoggedInUserView email={user.email} onLogout={onLogoutACB} />;

    if (loginError.value)
        return <EmailPasswordAuthView onSignIn = {onLoginACB} onSignUp={onSignUpACB} error={loginError.value} />;
    else
        return <EmailPasswordAuthView onSignIn = {onLoginACB} onSignUp={onSignUpACB} />;

    function onLoginACB(username: string, password: string): void {
        loginError.value = null;

        authModel.signInWithEmailAndPassword(username, password)
            .catch(function loginErrorACB(error: Error): void {
                loginError.value = error;
            });
    }

    function onSignUpACB(username: string, password: string): void {
        loginError.value = null;

        authModel.createUserWithEmailAndPassword(username, password)
            .catch(function signUpErrorACB(error: Error): void {
                loginError.value = error;
            });
    }

    function onLogoutACB(): void {
        authModel.signOutGoogle();
    }
}
