import type { JSX } from "react";

interface LoginWithViewProps {
    provider: string;
    onLogin: () => void;
    error?: Error | null;
}

export function LoginWithView(props: LoginWithViewProps): JSX.Element {
    return <div>
        <button onClick={props.onLogin}>Log in with {props.provider}</button>
        {props.error && <p>{props.error.toString()}</p>}
    </div>;
}
