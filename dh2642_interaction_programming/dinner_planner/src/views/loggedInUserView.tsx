import type { JSX } from "react";

interface LoggedInUserViewProps {
    email?: string | null;
    onLogout: () => void;
}

export function LoggedInUserView(props: LoggedInUserViewProps): JSX.Element {
    return <div>
        <span>{props.email}</span>
        <button onClick={props.onLogout}>logout</button>
    </div>;
}
