
import type { JSX, MouseEvent } from "react";

interface EmailPasswordAuthViewProps {
    onSignIn: (email: string, password: string) => void;
    onSignUp: (email: string, password: string) => void;
    error?: Error | null;
}

export function EmailPasswordAuthView(props: EmailPasswordAuthViewProps): JSX.Element {
    return (
        <form>
            <input type="email" placeholder="Email" autoComplete="email" />
            <input type="password" placeholder="Password" />
            <span>Sign up?</span>
            <input type="checkbox" />
            <button type="button" onClick={onSubmitACB}>Sign in/Sign up</button>
            {props.error && <p>{props.error.toString()}</p>}
        </form>
    );

    function onSubmitACB(event: MouseEvent<HTMLButtonElement>): void {
        const children = event.currentTarget.form?.children;
        if (!children) return;
        const email = (children[0] as HTMLInputElement).value;
        const password = (children[1] as HTMLInputElement).value;
        const shouldSignUp = (children[3] as HTMLInputElement).checked;

        if (!email || !password) return;
        if (shouldSignUp) props.onSignUp(email, password);
        else props.onSignIn(email, password);
    }
}
